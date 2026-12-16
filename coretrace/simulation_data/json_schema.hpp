#ifndef JSONSCHEMA_H
#define JSONSCHEMA_H

#include <nlohmann/json.hpp>

#include <string>

#include <simulation_data.hpp>

namespace SolTrace::Data {

/// Current on-disk simulation JSON schema version.
const std::string kSchemaVersion = "2026.11.30";

/// Write a simulation using the current schema. Elements reference shared
/// resources by ID; see docs/json_schema.md for the documented JSON structure.
void write_json_file(SimulationData& sd, std::string filename);

/// @brief Load simulation data from a JSON file, upgrading older schema
///        versions to the current schema as needed.
/// @param sd SimulationData object to populate.
/// @param filename Path to the JSON file to load.
/// @param upgrade_log Optional pointer to a string that will be populated
///        with a human-readable description of any schema upgrades applied
///        during load. Left untouched if no upgrade was needed. Pass
///        nullptr (default) if this information is not needed.
void load_json_file(SimulationData& sd, std::string filename, std::string* upgrade_log = nullptr);

}

#endif