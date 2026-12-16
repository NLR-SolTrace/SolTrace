# Unit tests

The unit tests are GoogleTest executables registered with CTest. They are
organized by component under `google-tests/unit-tests/`; the `common/`
directory contains test helpers shared by multiple targets.

## Layout

```text
google-tests/unit-tests/
├── common/
├── examples/               (executable public-API examples)
├── simulation_data/
│   └── cst-templates/
├── simulation_results/
├── simulation_runner/
│   ├── native_runner/
│   ├── embree_runner/       (when Embree support is enabled)
│   └── optix_runner/        (when OptiX support is enabled)
└── gui/                     (when SOLTRACE_BUILD_GUI is enabled)
```

## Targets

With `SOLTRACE_BUILD_TESTS=ON`, the following unit-test targets are registered
with CTest:

| Target | Contents | Condition |
|---|---|---|
| `SimulationDataUnitTests` | Simulation model, elements, geometry, optics, JSON, and related utilities | Always |
| `CSTUnitTests` | Concentrating solar technology templates | Always |
| `SimulationResultsUnitTests` | Simulation result data | Always |
| `NativeRunnerUnitTests` | Native runner, calculators, and tracing behavior | Always |
| `ModelApiExamples` | Runnable examples of model construction, JSON, resources, and tracing | Always |
| `EmbreeRunnerUnitTests` | Embree runner tests | `SOLTRACE_BUILD_EMBREE_SUPPORT=ON` |
| `OptixRunnerUnitTests` | OptiX runner tests | `SOLTRACE_BUILD_OPTIX_SUPPORT=ON` |
| `GUIUnitTests` | GUI data, conversion, hierarchy, popup, and scripting tests | `SOLTRACE_BUILD_GUI=ON` |

The Embree and OptiX runner tests are conditional; there is no
`SimulationRunnerUnitTests` executable. `CSTUnitTests` is a separate target
under `simulation_data/cst-templates/`. GUI tests require the Qt version and
components found by the GUI CMake configuration.

These are unit tests, not the separate `RegressionTests` target or the
conditional `CSTRegressionTests` target configured in the regression-test
directories. Regression and round-robin test configuration is maintained
separately from this README.

## Configure, build, and run

Configure from the repository root. To configure the core unit tests without
the Qt GUI test target:

```sh
cmake -S . -B build \
    -DSOLTRACE_BUILD_TESTS=ON \
    -DSOLTRACE_BUILD_GUI=OFF
```

Build one or more test executables by target name:

```sh
cmake --build build --target SimulationDataUnitTests NativeRunnerUnitTests
```

Run all CTest-registered tests, or select a unit-test executable by its CTest
name:

```sh
ctest --test-dir build --output-on-failure
ctest --test-dir build -R '^SimulationDataUnitTests$' --output-on-failure
```

Enable the optional backend targets when configuring, and provide the
backend's required dependencies:

```sh
cmake -S . -B build-embree \
    -DSOLTRACE_BUILD_TESTS=ON \
    -DSOLTRACE_BUILD_GUI=OFF \
    -DSOLTRACE_BUILD_EMBREE_SUPPORT=ON
```

Use `-DSOLTRACE_BUILD_OPTIX_SUPPORT=ON` for OptiX. The project README
documents backend prerequisites.

To select individual GoogleTest cases, pass `--gtest_filter` to the relevant
test executable. Executable paths are generated inside the build tree and
depend on the CMake generator and configuration; CTest's `-R` option is
portable for selecting whole test targets.
