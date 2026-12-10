# Simulation JSON schema

The current simulation schema version is `2026.11.30`. The writer records this
value in the top-level `schema_version` field.
`SimulationData::import_json_file` accepts older supported versions and
upgrades them before loading.

## Top-level structure

| Field | Contents |
|---|---|
| `schema_version` | Schema version string |
| `simulation_parameters` | Ray-count, location, and other simulation settings |
| `ray_sources` | Ray sources keyed by source ID |
| `optical_properties` | Shared optical property sets keyed by optics ID |
| `geometries` | Shared aperture/surface pairs keyed by geometry ID |
| `elements` | Top-level elements, with composite and stage children nested below them |

The writer currently emits the ID-keyed collections and `elements` as JSON
objects. The loader and upgrade path accept object- or array-valued `elements`
collections, including nested collections.

All registered resources are written, including unused entries. Pruning is an
explicit model operation and does not happen as a side effect of saving.

## Element and resource IDs

Every element, including composites and stages, has a positive, model-unique
`my_id`. A single element refers to shared resources with `opt_id` and
`geom_id`; the matching entries live in the top-level `optical_properties` and
`geometries` tables. Resource IDs are non-negative and unique within their
table. Built-in optics may use a reserved negative ID and are not written to
the optics table.

IDs are preserved on load and save. On input, missing or null element IDs are
allocated after explicit IDs have been reserved. Duplicate, non-positive, or
non-integer element IDs are rejected.

## Upgrades

Supported schema upgrades are chained through `2025.11.12`, `2026.07.15`,
`2026.11.11`, and the current `2026.11.30` schema. The final upgrade extracts
inline aperture/surface data into the shared `geometries` table and replaces
the inline data with `geom_id` references. Identical inline geometry values
are interned during migration.

Older files that contain an exactly duplicated top-level composite as well as
the same composite nested under a stage are normalized by removing the
redundant top-level copy. Other conflicting or invalid element IDs remain
errors. An optional upgrade-log output from `import_json_file` describes
changes made during loading.
