# C++ SimulationData API

The current C++ model API is in `coretrace/simulation_data/`. It defines
`SolTrace::Data::SimulationData`, model-scoped element creation, shared
geometry and optical-property resources, ray sources, and JSON input/output.
This is the API for new C++ model work; it is separate from the unmaintained
legacy `coretrace` ray-tracing interface.

The Python API is currently unavailable while it is being updated for this
model API. See the repository [README](../README.md) for its status.

## Include and namespace

Include `simulation_data_api.hpp` and use the `SolTrace::Data` namespace:

```cpp
#include <simulation_data_api.hpp>

using namespace SolTrace::Data;
```

The headers are in `coretrace/simulation_data/` in a source-tree build. The
umbrella header provides the model, element, geometry, optics, ray-source,
JSON, and utility APIs.

`simulation_data_export.hpp` includes the same umbrella header and imports
selected names into the global namespace. It can be convenient in small
programs, but may conflict with other libraries or application names. Prefer
`simulation_data_api.hpp` and `SolTrace::Data` in general-purpose code.

## Create and register elements

Elements belong to one `SimulationData` model. Create them through that model
or its `ModelContext`; an element ID is assigned immediately and is available
before the element is registered. Call `commit()` on the returned
`PendingElement` to validate and register it. A composite or stage is committed
with its child tree.

```cpp
#include <simulation_data_api.hpp>

using namespace SolTrace::Data;

int main()
{
    SimulationData model;

    OpticalPropertySet mirror_optics(InteractionType::REFLECTION, "Mirror");
    mirror_optics.set_ideal_reflection(OpticalSide::Both);
    mirror_optics.set_errors(
        OpticalSide::Both, DistributionType::NONE, 0.0, 0.0);
    const OpticsRef optics = model.add_optical_property_set(mirror_optics);

    auto stage = model.create_element<StageElement>(0);
    auto mirror = stage->create_child<SingleElement>();
    mirror->set_geometry(model.find_or_add_geometry(
        Geometry("Mirror", make_aperture<Rectangle>(1.0, 1.0),
                 make_surface<Flat>())));
    mirror->set_optical_property_set(optics);

    const element_id mirror_id = mirror->get_id();
    stage.commit();

    model.export_json_file("simulation.json");
    return mirror_id > 0 ? 0 : 1;
}
```

The example creates a model and writes it to JSON; add a ray source and the
other required simulation settings when preparing a model for tracing.

`create_element_with_id<T>(id, ...)` is available for recreating a saved ID.
Ordinary application code should generally let the model allocate IDs. IDs
are unique within a model, are not reused, and are preserved by JSON reads and
writes. Do not mix elements or resource references created for different
models.

## Shared geometry and optics

Geometry and optical-property sets are model-owned shared resources. Register
them with `add_geometry()` or `add_optical_property_set()`, then assign their
references to elements. Use `find_or_add_geometry()` or
`find_or_add_optical_property_set()` to reuse an equal resource when available;
the corresponding `add_*` methods create a separate entry.

Changing a shared resource affects every element that references it. Removing
or pruning a resource expires its references. Pruning only considers
registered elements, not pending elements; see the API comments in
`simulation_data.hpp` for the pruning contract.

## JSON input and output

Use `import_json_file()` and `export_json_file()` on `SimulationData` to load
or save a model. Import upgrades supported older schemas to the current
format. Import errors and export errors are reported as exceptions. The
[JSON schema guide](json_schema.md) documents the on-disk fields, IDs, and
upgrade behavior.

## Build integration

The project requires C++17 and CMake 3.19 or newer. From the repository root,
the core model library is available as the `simdata` CMake target. Link it to
code that uses `SimulationData`; ray tracing uses a separate runner target,
such as `native_runner`. The [repository README](../README.md) has the general
build instructions.
