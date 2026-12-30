/**
 * @file simdata_io.hpp
 * @brief Simulation data input/output operations
 *
 * Provides functions for reading and writing simulation data
 * to various file formats and data exchange mechanisms.
 * Includes support for SolTrace input files (.stinput) and
 * other data formats.
 */

#ifndef SIMDATA_H
#define SIMDATA_H

#include <string>
#include "simulation_data.hpp"

namespace SolTrace::Data {

DistributionType char_to_distribution(const char dist_char);
char distribution_to_char(const DistributionType dist);

SunShape char_to_sunshape(const char dist_char);
char sunshape_to_char(const SunShape dist);

ApertureType char_to_aperture(const char aperture_char);
char aperture_to_char(const ApertureType aperture);

SurfaceType char_to_surface(const char surface_char);
char surface_to_char(const SurfaceType surface);

InteractionType int_to_interaction(const int interaction_int);
int interaction_to_int(const InteractionType interaction);

/**
* @brief Lookup an enumeration value from its string representation.
*
* Performs a reverse lookup on a forward (enum->string) map to find the
* enumeration value whose associated string exactly matches @p str.
* If no match is found, the provided @p unknown value is returned.
*
* @tparam EnumT Enumeration type.
* @param str String to search for.
* @param forward_map Map from enumeration values to their string names.
* @param unknown Fallback value returned when @p str is not present.
* @return Matching enumeration value, or @p unknown if not found.
*
*/
template<typename EnumT>
EnumT get_enum_from_string(const std::string& str, 
    const std::map<EnumT, std::string>& forward_map, 
    EnumT unknown)
{
    for (const auto& key_pair : forward_map)
    {
        if (key_pair.second == str)
        {
            return key_pair.first;
        }
    }

    return unknown;
}
bool load_stinput_file(SimulationData& sd, std::string filename,
                       std::string* error = nullptr);

} // namespace SolTrace::Data

#endif
