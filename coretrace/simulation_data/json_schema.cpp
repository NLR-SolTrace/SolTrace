#include "json_schema.hpp"

#include <algorithm>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <json_helpers.hpp>
#include <single_element.hpp>
#include <stage_element.hpp>
#include <sun.hpp>
#include <surface.hpp>


namespace SolTrace::Data
{

// Private

bool upgrade_20251112_20260715(nlohmann::ordered_json& jroot,
                               std::string&            change_log)
{
    using json = nlohmann::ordered_json;

    // Major change: Optical properties consolidated to shared
    // group in SimulationData. Previously each single element
    // carried its own inline "optics_front"/"optics_back" nodes;
    // now elements reference a shared "opt_id" that indexes into
    // a top level "optical_properties" node.

    // Only handle the specific version this function is named for.
    std::string schema_version = jroot.value("schema_version", "");
    if (schema_version != "2025.11.12") { return false; }

    try
    {
        std::map<std::string, optics_id> signature_to_id;
        json                             joptics_top = json::object();
        optics_id                        next_id     = 0;

        std::function<void(json&)> process_element = [&](json& jelement)
        {
            if (jelement.contains("elements") &&
                jelement["elements"].is_structured())
            {
                for (auto& [child_key, jchild] : jelement["elements"].items())
                {
                    process_element(jchild);
                }
            }

            if (!jelement.contains("optics_front") ||
                !jelement.contains("optics_back"))
            {
                return;
            }

            json joptics_front = jelement.at("optics_front");
            json joptics_back  = jelement.at("optics_back");

            json jcombined       = json::object();
            jcombined["my_type"] = joptics_front.at("my_type");
            jcombined["refraction_index_front"] =
                joptics_front.at("refraction_index_front");
            jcombined["refraction_index_back"] =
                joptics_front.at("refraction_index_back");

            json jfront = json::object();
            jfront["error_distribution_type"] =
                joptics_front.at("error_distribution_type");
            jfront["transmissivity"]    = joptics_front.at("transmissivity");
            jfront["reflectivity"]      = joptics_front.at("reflectivity");
            jfront["slope_error"]       = joptics_front.at("slope_error");
            jfront["specularity_error"] = joptics_front.at("specularity_error");

            json jback = json::object();
            jback["error_distribution_type"] =
                joptics_back.at("error_distribution_type");
            jback["transmissivity"]    = joptics_back.at("transmissivity");
            jback["reflectivity"]      = joptics_back.at("reflectivity");
            jback["slope_error"]       = joptics_back.at("slope_error");
            jback["specularity_error"] = joptics_back.at("specularity_error");

            jcombined["front"] = jfront;
            jcombined["back"]  = jback;

            std::string signature = jcombined.dump();

            optics_id opt_id;
            auto      found = signature_to_id.find(signature);
            if (found != signature_to_id.end()) { opt_id = found->second; }
            else
            {
                opt_id                     = next_id++;
                signature_to_id[signature] = opt_id;

                std::stringstream ss;
                ss << "Legacy Optics " << opt_id;
                jcombined["my_name"] = ss.str();

                joptics_top[std::to_string(opt_id)] = jcombined;
            }

            jelement.erase("optics_front");
            jelement.erase("optics_back");
            jelement["opt_id"] = opt_id;
        };

        if (!jroot.contains("elements") || !jroot["elements"].is_structured())
        {
            return false;
        }

        for (auto& [key, jelement] : jroot["elements"].items())
        {
            process_element(jelement);
        }

        jroot["optical_properties"] = joptics_top;
        jroot["schema_version"]     = "2026.07.15";

        // Describe what changed, for user-facing reporting.
        std::stringstream log;
        log << "[2025.11.12 -> 2026.07.15] Consolidated per-element "
               "optical properties into a shared \"optical_properties\" "
               "node. Extracted "
            << joptics_top.size()
            << " unique optical property set(s); each affected element "
               "now references its set via \"opt_id\" instead of "
               "inline \"optics_front\"/\"optics_back\" data.\n";
        change_log += log.str();
    }
    catch (const json::exception& e)
    {
        std::cerr << "upgrade_20251112_20260715 failed: " << e.what() << '\n';
        return false;
    }
    catch (const std::exception& e)
    {
        std::cerr << "upgrade_20251112_20260715 failed: " << e.what() << '\n';
        return false;
    }

    return true;
}

bool upgrade_20260715_20261111(nlohmann::ordered_json& jroot,
                               std::string&            change_log)
{
    using json = nlohmann::ordered_json;

    // Major change: Parabola surfaces are defined by vertex curvatures
    // ("vertex_curv_x"/"vertex_curv_y", c = 1/(2f)) instead of focal
    // lengths ("focal_length_x"/"focal_length_y"). Previously a flat
    // direction was stored as an infinite focal length (serialized as
    // null) or, by legacy GUI/template convention, as 0. Both now map
    // to a curvature of 0. Parabolas flat in both directions become FLAT.

    // Only handle the specific version this function is named for.
    std::string schema_version = jroot.value("schema_version", "");
    if (schema_version != "2026.07.15") { return false; }

    const std::string parabola_type = SurfaceTypeMap.at(SurfaceType::PARABOLA);
    const std::string flat_type     = SurfaceTypeMap.at(SurfaceType::FLAT);

    try
    {
        int n_converted = 0;
        int n_to_flat   = 0;

        auto focal_to_curv = [](const json& jsurface, const char* key)
        {
            if (!jsurface.contains(key) || jsurface.at(key).is_null())
            {
                return 0.0; // inf serialized as null => flat
            }
            double f = jsurface.at(key).get<double>();
            if (f == 0.0)
            {
                // Legacy convention: the GUI (curvature 0 -> focal 0) and the
                // trough/fresnel templates stored a flat direction as 0.
                return 0.0;
            }
            return Parabola::curvature_from_focal_length(f);
        };

        std::function<void(json&)> process_element = [&](json& jelement)
        {
            // "elements" may be stored as an object (keyed) or an array
            if (jelement.contains("elements") &&
                jelement["elements"].is_structured())
            {
                for (auto& [child_key, jchild] : jelement["elements"].items())
                {
                    process_element(jchild);
                }
            }

            if (!jelement.contains("surface")) { return; }

            json& jsurface = jelement["surface"];
            if (jsurface.value("surface_type", "") != parabola_type) { return; }

            double cx = focal_to_curv(jsurface, "focal_length_x");
            double cy = focal_to_curv(jsurface, "focal_length_y");

            json jnew = json::object();
            if (cx == 0.0 && cy == 0.0)
            {
                jnew["surface_type"] = flat_type;
                n_to_flat++;
            }
            else
            {
                jnew["surface_type"]  = parabola_type;
                jnew["vertex_curv_x"] = cx;
                jnew["vertex_curv_y"] = cy;
                n_converted++;
            }
            jsurface = jnew;
        };

        if (jroot.contains("elements") && jroot["elements"].is_structured())
        {
            for (auto& [key, jelement] : jroot["elements"].items())
            {
                process_element(jelement);
            }
        }

        jroot["schema_version"] = "2026.11.11";

        // Describe what changed, for user-facing reporting.
        std::stringstream log;
        log << "[2026.07.15 -> 2026.11.11] Parabola surfaces now use vertex "
               "curvatures (\"vertex_curv_x\"/\"vertex_curv_y\", c = 1/(2f)) "
               "instead of focal lengths. Converted "
            << n_converted << " parabola surface(s)";
        if (n_to_flat > 0)
        {
            log << "; " << n_to_flat
                << " parabola surface(s) flat in both directions were "
                   "replaced with FLAT surfaces";
        }
        log << ".\n";
        change_log += log.str();
    }
    catch (const json::exception& e)
    {
        std::cerr << "upgrade_20260715_20261111 failed: " << e.what() << '\n';
        return false;
    }
    catch (const std::invalid_argument& e)
    {
        std::cerr << "upgrade_20260715_20261111 failed: " << e.what() << '\n';
        return false;
    }
    catch (const std::exception& e)
    {
        std::cerr << "upgrade_20260715_20261111 failed: " << e.what() << '\n';
        return false;
    }

    return true;
}

// Older loaders ignored `my_id`, so legacy files can contain IDs that the
// current loader rejects. In the same pre-order the loader uses, keep the first
// use of each valid ID and set invalid IDs and later duplicates to null, so the
// loader gives those elements new IDs.
static void repair_legacy_element_ids(nlohmann::ordered_json& jelements,
                                      std::set<element_id>&   kept_ids,
                                      size_t&                 invalid_ids,
                                      size_t&                 duplicate_ids)
{
    for (auto& [key, jelement] : jelements.items())
    {
        if (!jelement.is_object()) { continue; }
        try
        {
            const auto id = json_get_saved_element_id(jelement);
            if (id.has_value() && !kept_ids.insert(*id).second)
            {
                jelement["my_id"] = nullptr;
                ++duplicate_ids;
            }
        }
        catch (const std::invalid_argument&)
        {
            jelement["my_id"] = nullptr;
            ++invalid_ids;
        }
        if (jelement.contains("elements") &&
            jelement["elements"].is_structured())
        {
            repair_legacy_element_ids(
                jelement["elements"], kept_ids, invalid_ids, duplicate_ids);
        }
    }
}

bool upgrade_20261111_20261130(nlohmann::ordered_json& jroot,
                               std::string&            change_log)
{
    using json = nlohmann::ordered_json;

    if (jroot.value("schema_version", "") != "2026.11.11") { return false; }
    if (!jroot.contains("elements") || !jroot["elements"].is_structured())
    {
        throw std::invalid_argument(
            "The 2026.11.11 JSON file has no valid elements collection.");
    }

    json&                            elements = jroot["elements"];
    std::vector<json>                nested_composites;
    std::function<void(const json&)> collect_nested = [&](const json& element)
    {
        if (!element.is_object() || !element.contains("elements") ||
            !element["elements"].is_structured())
        {
            return;
        }
        for (const auto& [key, child] : element["elements"].items())
        {
            if (child.is_object() && child.value("is_composite", false) &&
                !child.value("is_stage", false))
            {
                nested_composites.push_back(child);
            }
            collect_nested(child);
        }
    };
    for (const auto& [key, element] : elements.items())
    {
        collect_nested(element);
    }

    size_t removed_top_level_copies = 0;
    auto   is_redundant_copy        = [&](const json& candidate)
    {
        return candidate.is_object() &&
               candidate.value("is_composite", false) &&
               !candidate.value("is_stage", false) &&
               std::find(nested_composites.begin(),
                         nested_composites.end(),
                         candidate) != nested_composites.end();
    };
    if (elements.is_array())
    {
        for (size_t i = 0; i < elements.size();)
        {
            if (is_redundant_copy(elements[i]))
            {
                elements.erase(elements.begin() + i);
                ++removed_top_level_copies;
            }
            else
            {
                ++i;
            }
        }
    }
    else
    {
        for (auto it = elements.begin(); it != elements.end();)
        {
            if (is_redundant_copy(it.value()))
            {
                it = elements.erase(it);
                ++removed_top_level_copies;
            }
            else
            {
                ++it;
            }
        }
    }

    std::set<element_id> kept_ids;
    size_t               invalid_ids   = 0;
    size_t               duplicate_ids = 0;
    repair_legacy_element_ids(elements, kept_ids, invalid_ids, duplicate_ids);

    json                               geometries = json::object();
    std::map<std::string, geometry_id> geometry_ids;
    std::function<void(json&)>         process_element = [&](json& element)
    {
        const bool has_aperture = element.contains("aperture");
        const bool has_surface  = element.contains("surface");
        if (has_aperture || has_surface)
        {
            if (!has_aperture || !has_surface)
            {
                throw std::invalid_argument(
                    "A legacy element must contain both aperture and surface.");
            }

            json signature;
            signature["aperture"] = element.at("aperture");
            signature["surface"]  = element.at("surface");
            const std::string key = signature.dump();

            geometry_id id;
            const auto  found = geometry_ids.find(key);
            if (found != geometry_ids.end()) { id = found->second; }
            else
            {
                id = static_cast<geometry_id>(geometry_ids.size());
                geometry_ids.emplace(key, id);
                json geometry       = std::move(signature);
                geometry["my_name"] = "Geometry " + std::to_string(id);
                geometries[std::to_string(id)] = std::move(geometry);
            }

            element.erase("aperture");
            element.erase("surface");
            element["geom_id"] = id;
        }

        if (element.contains("elements") && element["elements"].is_structured())
        {
            for (auto& [key, child] : element["elements"].items())
            {
                process_element(child);
            }
        }
    };
    for (auto& [key, element] : elements.items())
    {
        process_element(element);
    }

    jroot["geometries"]     = std::move(geometries);
    jroot["schema_version"] = "2026.11.30";

    std::stringstream log;
    log << "[2026.11.11 -> 2026.11.30] Extracted " << geometry_ids.size()
        << " shared geometry value(s) into the \"geometries\" table and "
           "replaced inline aperture/surface data with \"geom_id\"";
    if (removed_top_level_copies > 0)
    {
        log << "; removed " << removed_top_level_copies
            << " exact redundant top-level composite copy/copies";
    }
    if (invalid_ids > 0 || duplicate_ids > 0)
    {
        log << "; cleared " << invalid_ids << " invalid and " << duplicate_ids
            << " duplicate element ID(s), which receive new IDs";
    }
    log << ".\n";
    change_log += log.str();
    return true;
}

namespace
{

// One tab per nesting level. Editors render this at whatever width the reader
// prefers, but it costs 1 byte per level instead of kJsonIndentSpaces.
const std::string kIndentUnit = "\t";

// Maximum rendered length of an object whose members are all scalars before
// it is expanded onto multiple lines.
const int kInlineObjectCharLimit = 100;

bool is_scalar(const nlohmann::ordered_json& j)
{ return !j.is_object() && !j.is_array(); }

// True if every child is a scalar, so the container may be emitted on one line.
bool is_leaf_container(const nlohmann::ordered_json& j)
{
    for (const auto& child : j)
    {
        if (!is_scalar(child)) return false;
    }
    return true;
}

void write_indent(std::ostream& os, int depth)
{
    for (int i = 0; i < depth; i++)
        os << kIndentUnit;
}

// Pretty-prints json with leaf arrays and short leaf objects collapsed onto a
// single line. Output remains valid, human readable json and all values are
// emitted exactly as nlohmann::dump() would write them.
void write_compact_json(std::ostream&                 os,
                        const nlohmann::ordered_json& j,
                        int                           depth)
{
    if (is_scalar(j))
    {
        os << j.dump();
        return;
    }

    const bool is_array = j.is_array();
    const char open     = is_array ? '[' : '{';
    const char close    = is_array ? ']' : '}';

    if (j.empty())
    {
        os << open << close;
        return;
    }

    if (is_leaf_container(j))
    {
        if (is_array)
        {
            // Leaf arrays are always inlined, but avoid materializing a full
            // in-memory dump string for very large arrays.
            os << '[';
            for (size_t i = 0; i < j.size(); ++i)
            {
                if (i > 0) os << ',';
                os << j[i].dump();
            }
            os << ']';
            return;
        }

        // Leaf objects are inlined only if they are short enough. Avoid
        // constructing a full in-memory dump string just to measure length.
        size_t rendered_len = 2; // '{' + '}'
        size_t index        = 0;
        bool   fits_inline  = true;

        for (auto it = j.begin(); it != j.end(); ++it, ++index)
        {
            const std::string key_dump =
                nlohmann::ordered_json(it.key()).dump();
            const std::string value_dump = it.value().dump();

            // key + ": " + value
            rendered_len += key_dump.size() + 2 + value_dump.size();
            // comma between members
            if (index + 1 < j.size()) rendered_len += 1;

            if (rendered_len > static_cast<size_t>(kInlineObjectCharLimit))
            {
                fits_inline = false;
                break;
            }
        }

        if (fits_inline)
        {
            os << '{';
            index = 0;
            for (auto it = j.begin(); it != j.end(); ++it, ++index)
            {
                if (index > 0) os << ',';
                os << nlohmann::ordered_json(it.key()).dump() << ": "
                   << it.value().dump();
            }
            os << '}';
            return;
        }
    }

    os << open << '\n';

    size_t index = 0;
    for (auto it = j.begin(); it != j.end(); ++it, ++index)
    {
        write_indent(os, depth + 1);
        if (!is_array) os << nlohmann::ordered_json(it.key()).dump() << ": ";

        write_compact_json(os, it.value(), depth + 1);

        if (index + 1 < j.size()) os << ',';
        os << '\n';
    }

    write_indent(os, depth);
    os << close;
}

} // namespace

// Adds the element IDs saved in `jelements` and everything nested in it to
// `ids`. Throws std::invalid_argument for an ID that is not valid or that
// appears twice.
static void collect_saved_element_ids(const nlohmann::ordered_json& jelements,
                                      std::set<element_id>&         ids)
{
    for (auto& [key, jelement] : jelements.items())
    {
        const auto id = json_get_saved_element_id(jelement);
        if (id.has_value() && !ids.insert(*id).second)
        {
            std::stringstream ss;
            ss << "Element ID " << *id << " appears more than once in the file";
            throw std::invalid_argument(ss.str());
        }
        if (jelement.contains("elements"))
        {
            collect_saved_element_ids(jelement.at("elements"), ids);
        }
    }
}

// Creates an element of type `T` from its JSON node, with its saved ID if it
// has one and a new ID if it does not.
template <class T>
static PendingElement<T>
create_from_json(SimulationData&                   sd,
                 const nlohmann::ordered_json&     jelement,
                 const OpticalPropertySetResolver& resolve_optics,
                 const GeometryResolver&           resolve_geometry)
{
    const auto id = json_get_saved_element_id(jelement);
    if (id.has_value())
    {
        return sd.create_element_with_id<T>(
            *id, jelement, resolve_optics, resolve_geometry);
    }
    return sd.create_element<T>(jelement, resolve_optics, resolve_geometry);
}

// Public

void write_json_file(SimulationData& sd, std::string filename)
{
    using json = nlohmann::ordered_json;

    for (auto it = sd.get_iterator(); !sd.is_at_end(it); ++it)
    {
        const auto& element = it->second;
        if (element->is_top_level()) { element->enforce_user_fields_set(); }
    }

    // Create empty object
    json root;

    // Write general meta data
    {
        root["schema_version"]     = kSchemaVersion;
        root["number_of_elements"] = sd.get_number_of_elements();
    }

    // Write parameters
    {
        json jpar;
        sd.get_simulation_parameters().write_json(jpar);
        root["simulation_parameters"] = jpar;
    }

    // Write ray sources
    {
        json jsources;
        for (auto it = sd.get_ray_source_iterator();
             !sd.is_ray_source_at_end(it);
             ++it)
        {
            json jsrc;

            SolTrace::Data::ray_source_id i          = it->first;
            auto                          ray_source = it->second;

            // Check source type
            if (auto sun_ptr =
                    std::dynamic_pointer_cast<SolTrace::Data::Sun>(ray_source))
            {
                sun_ptr->write_json(jsrc);
            }
            else
            {
                // UNSUPPORTED type
                throw std::runtime_error("Unsupported ray source type");
            }

            jsources[std::to_string(i)] = jsrc;
        }

        root["ray_sources"] = jsources;
    }

    // Write optical properties
    {
        json joptics_top;
        for (auto it = sd.get_optics_iterator(); !sd.is_optics_at_end(it); ++it)
        {
            json joptics;

            SolTrace::Data::optics_id id         = it->first;
            auto                      optics_set = it->second;

            optics_set->write_json(joptics);

            joptics_top[std::to_string(id)] = joptics;
        }
        root["optical_properties"] = joptics_top;
    }

    // Write shared geometries
    {
        json jgeometries_top;
        for (auto it = sd.get_geometry_iterator(); !sd.is_geometry_at_end(it);
             ++it)
        {
            json jgeometry;
            it->second->write_json(jgeometry);
            jgeometries_top[std::to_string(it->first)] = jgeometry;
        }
        root["geometries"] = jgeometries_top;
    }

    // Write Elements
    {
        json jelements_top;
        int  i_top = 0;
        for (auto it = sd.get_iterator(); !sd.is_at_end(it); ++it)
        {
            json jelement;
            auto element = it->second;

            if (!element->is_top_level())
            {
                // Skip elements that are inside a stage or composite. They are
                // written, once, inside their parent.
                continue;
            }

            element->write_json(jelement);

            jelements_top[std::to_string(i_top)] = jelement;
            i_top++;
        }

        root["elements"] = jelements_top;
    }

    // Write to disk
    std::ofstream ofs(filename, std::ios::out | std::ios::trunc);
    if (!ofs.is_open()) throw std::runtime_error("Failure writing json");
    write_compact_json(ofs, root, 0);
    ofs << '\n';

    return;
}

void load_json_file(SimulationData& sd,
                    std::string     filename,
                    std::string*    upgrade_log)
{
    using json = nlohmann::ordered_json;

    // Clear simulation data
    sd.clear();

    // Load json file
    std::ifstream ifs(filename);
    if (!ifs.is_open()) throw std::runtime_error("Failure opening json");

    // Load json from file stream
    json root;
    ifs >> root;

    // File meta data
    std::string schema_version = root.at("schema_version");

    // Upgrade to modern version
    std::string local_upgrade_log;
    if (schema_version == "2025.11.12")
    {
        if (!upgrade_20251112_20260715(root, local_upgrade_log))
        {
            throw std::runtime_error("Failed to upgrade JSON file schema from "
                                     "2025.11.12 to 2026.07.15");
        }
        schema_version = root.at("schema_version").get<std::string>();
    }
    if (schema_version == "2026.07.15")
    {
        if (!upgrade_20260715_20261111(root, local_upgrade_log))
        {
            throw std::runtime_error("Failed to upgrade JSON file schema from "
                                     "2026.07.15 to 2026.11.11");
        }
        schema_version = root.at("schema_version").get<std::string>();
    }
    if (schema_version == "2026.11.11")
    {
        if (!upgrade_20261111_20261130(root, local_upgrade_log))
        {
            throw std::runtime_error(
                "Failed to upgrade JSON file schema from 2026.11.11 to "
                "2026.11.30");
        }
        schema_version = root.at("schema_version").get<std::string>();
    }

    if (upgrade_log != nullptr && !local_upgrade_log.empty())
    {
        *upgrade_log = local_upgrade_log;
    }

    // Check file is up to date
    if (root.at("schema_version") != kSchemaVersion)
    {
        std::stringstream ss;
        ss << "Unsupported or unrecognized schema version: "
           << root.at("schema_version").get<std::string>();
        throw std::runtime_error(ss.str());
    }

    // Simulation parameters
    SolTrace::Data::SimulationParameters& sim_par =
        sd.get_simulation_parameters();
    json jpar = root["simulation_parameters"];
    sim_par   = SolTrace::Data::SimulationParameters(jpar);

    // Ray sources
    json jsources = root["ray_sources"];
    for (auto& [key, jsrc] : jsources.items())
    {
        std::string source_type = jsrc.at("source_type");
        if (source_type != "Sun")
        {
            // UNSUPPORTED source type
            throw std::runtime_error("Unsupported ray source type");
        }

        // Make sun for simulation data
        auto sun = make_ray_source<Sun>(jsrc);
        sd.add_ray_source(sun);
    }

    // Optical properties
    json joptics = root.at("optical_properties");
    for (auto& [key, joptic] : joptics.items())
    {
        const optics_id opt_id = static_cast<optics_id>(std::stoll(key));
        // Built-in optics are never written, so every saved ID is 0 or more
        if (opt_id < 0)
        {
            std::stringstream ss;
            ss << "Invalid optical property set ID in JSON: " << key
               << ". IDs must be 0 or greater.";
            throw std::runtime_error(ss.str());
        }
        sd.restore_optical_property_set(opt_id, OpticalPropertySet(joptic));
    }

    // Shared geometries
    json jgeometries = root.at("geometries");
    for (auto& [key, jgeometry] : jgeometries.items())
    {
        const geometry_id geom_id = static_cast<geometry_id>(std::stoll(key));
        if (geom_id < 0)
        {
            std::stringstream ss;
            ss << "Invalid geometry ID in JSON: " << key
               << ". IDs must be 0 or greater.";
            throw std::runtime_error(ss.str());
        }
        sd.restore_geometry(geom_id, Geometry(jgeometry));
    }

    // Elements
    json jelements      = root["elements"];
    auto resolve_optics = [&sd](const optics_id id)
    { return sd.get_optical_property_set(id); };
    auto resolve_geometry = [&sd](const geometry_id id)
    {
        auto geometry = sd.get_geometry(id);
        if (!geometry.valid())
        {
            throw std::invalid_argument("Element references unknown geometry " +
                                        std::to_string(id));
        }
        return geometry;
    };

    // Check every saved element ID before creating anything, then move the ID
    // allocator past the highest one. An element without a saved ID is given
    // the next ID, which is then above every saved ID, so it cannot collide
    // with one that has not been created yet.
    std::set<element_id> saved_ids;
    collect_saved_element_ids(jelements, saved_ids);
    if (!saved_ids.empty())
    {
        sd.model_state->ids.skip_past(*saved_ids.rbegin());
    }

    for (auto& [key, jelement] : jelements.items())
    {
        // Check if stage
        // Note a stage is also a composite, so check stage first
        if (jelement.contains("is_stage") && jelement.at("is_stage") == true)
        {
            create_from_json<StageElement>(
                sd, jelement, resolve_optics, resolve_geometry)
                .commit();
        }
        // Composite
        else if (jelement.contains("is_composite") &&
                 jelement.at("is_composite") == true)
        {
            create_from_json<CompositeElement>(
                sd, jelement, resolve_optics, resolve_geometry)
                .commit();
        }
        // Single Element
        else
        {
            create_from_json<SingleElement>(
                sd, jelement, resolve_optics, resolve_geometry)
                .commit();
        }
    }

    return;
}


} // namespace SolTrace::Data
