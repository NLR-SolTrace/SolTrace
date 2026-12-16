# SolTrace Agent Guide

## Local Machine Notes

This file is shared and checked in; keep it free of machine-specific data.
At the start of each task, read `AGENTS.local.md` in the repository root if it
exists. It is git-ignored and holds facts about the current machine: tool and
dependency paths (Qt, Embree, OptiX/CUDA), installed versions, available
backends/hardware, build directory names, observed build/test timings, and known
local failures. Create it if missing, and record newly discovered or changed
machine-specific facts there rather than here. Local notes override the generic
defaults below for that machine only.

## Project And Navigation

SolTrace 4 models solar power and general optics through Monte Carlo ray tracing.
About 1,600 tracked files contain C++17 core code, Embree CPU/CUDA-OptiX GPU
backends, a Qt Quick/QML C++20 GUI, Python tools, and extensive fixtures.
Platforms: Linux, Windows, macOS; OptiX execution requires NVIDIA hardware.

- `coretrace/simulation_data/`: geometry, apertures, surfaces, optics, sun,
	JSON/legacy input conversion (`simdata_io.cpp`, `json_schema.cpp`), CST templates.
- `coretrace/simulation_results/`: ray records, grouped results, exports.
- `coretrace/simulation_runner/`: common `simulation_runner.hpp` interface;
	`native_runner/`, `embree_runner/`, `optix_runner/`. Native/Embree share optical
	hit handling in `native_runner/process_stage_hit.cpp`. GPU host code/shaders:
	`optix_runner/OptixCSP/src/`. Preserve backend parity.
- `coretrace/simdriver/main.cpp`: current CLI. Root `simdriver/` is not the
	configured driver. Older `coretrace/stapi.*`/`strace/` are optional legacy code.
- `gui/src/`: C++ data/ECS, IO, modules, jobs, analysis, scripting, scene models;
	`main.cpp` starts QML. `gui/ui/README.md` maps QML features/reusable controls.
- `google-tests/`: GoogleTest unit tests mirror core directories; shared helpers
	in `unit-tests/common/` and `test_tools/`; regression and round-robin fixtures.
- `scripts/release/`, `packaging/`: Python release tooling and installer templates.
	`projectdoc/` contains historical design material.
- Root: `CMakeLists.txt`, `.clang-format`, `.gitignore`, `CMakeSettings.json`,
  `README.md` (backends/API/license), `CONTRIBUTING.md`, `LICENSE.md`, `diff.txt`.
  `cmake/` holds dependencies/exports. GUI guidance: `gui/README.md`.
- `docs/`: offline guides indexed by `docs/README.md` (C++ SimulationData API,
  JSON schema, `simdriver` CLI). Update them with related API/schema/CLI changes.
- `google-tests/unit-tests/README.md`: current test targets and commands.
  CONTRIBUTING contains historical guidance.

## Bootstrap, Build, Test, Run

Work from the checkout root, not a parent workspace or `gui/`. Use Git, CMake
>=3.19 (>=3.20 for OptiX), C++17, and Make/Ninja; GUI requires C++20. Always
configure before building and build before testing. Isolate builds in
`build-agent`; never reuse another compiler's cache. Omit `-G`; `-G make` is invalid.

Ubuntu prerequisites: `build-essential cmake git libembree-dev libfontconfig1-dev`
(workflow-derived, not locally tested). Embree must be **4.x**, not 3.x;
if discovery fails, set `-Dembree_DIR=/path/to/lib/cmake/embree-4.x`.
CPM 0.42.1 downloads nlohmann/json 3.11.3 and GLM 1.0.3; FetchContent downloads
GoogleTest's `main` branch. First configuration needs GitHub access. Keep `_deps`
for incremental builds; optional `CPM_SOURCE_CACHE` does not cache GoogleTest.

Validated core/Embree sequence (GUI defaults ON, so always disable explicitly):

```sh
cmake -S . -B build-agent -DCMAKE_BUILD_TYPE=RelWithDebInfo -DSOLTRACE_BUILD_GUI=OFF -DSOLTRACE_BUILD_TESTS=ON -DSOLTRACE_BUILD_CORETRACE=OFF -DSOLTRACE_BUILD_EMBREE_SUPPORT=ON -DSOLTRACE_BUILD_OPTIX_SUPPORT=OFF
cmake --build build-agent --parallel 4
ctest --test-dir build-agent --output-on-failure
build-agent/coretrace/simdriver/simdriver gui/assets/examples/simple_test_case.stinput build-agent/smoke --rays 1000 --threads 1 --no-output --no-csv
```

Expect the CLI run to succeed and every CTest suite to pass. Append `--embree`
to exercise Embree. Without Embree, configure it OFF (no Embree validation). Unsupported
CLI backends fall back to native: check the runner. Use BOTH suppression flags;
`--no-output` alone writes an empty CSV. Output filenames are stems.

Narrow builds: `--target NativeRunnerUnitTests`, `SimulationDataUnitTests`,
`SimulationResultsUnitTests`, `CSTUnitTests`, or `EmbreeRunnerUnitTests`.
Narrow CTest: add `-R '^NativeRunnerUnitTests$'`. Binaries live under
`build-agent/google-tests/unit-tests/<source-subdirectory>/`. Discover with
`--gtest_list_tests` before filtering; zero tests is not validation. Register
new test sources in the neighboring `CMakeLists.txt`.

For CI parity, reconfigure with `-DCMAKE_BUILD_TYPE=Release`, rebuild, then rerun
CTest: Release adds performance tests and `CSTRegressionTests` even when
`FULL_FIELD_VALIDATION_TEST=OFF`. RelWithDebInfo is the cheaper first pass.
Clean: `cmake --build build-agent --clean-first --parallel 4`. Install after
building: `cmake --install build-agent --prefix "$PWD/build-agent/install"`.
Windows multi-config: build/test with `--config Release`/`-C Release`;
executable paths include configuration folders.

## GUI And Script Validation

For GUI, use `build-agent-gui`, the same options with GUI ON, Qt >=6.11 (Core,
Gui, Qml, Quick, Quick3D, Widgets, Graphs, Concurrent, LinguistTools;
QuickTimeline for QML), and Python. Set `CMAKE_PREFIX_PATH` to Qt if needed
(see `AGENTS.local.md` for this machine's path).
EnTT 3.16.0/magic_enum 0.9.7 are fetched. Build targets `SolTrace GUIUnitTests
simdriver`; run CTest with `-R '^GUIUnitTests$'`. Linux executable:
`build-agent-gui/gui/bin/SolTrace`; macOS: `build-agent-gui/gui/SolTrace.app`.
macOS binary Qt requires AppleClang/libc++,
not GCC/libstdc++.

Release scripts use the standard library; CI uses Python 3.12. Run
`python3 -m unittest discover -s scripts/release/tests -v` and
`python3 -m scripts.release.release_tools --help`. Follow
`scripts/release/README.md` for platform tools/staging; packaging is separate
from CMake install. Do not publish during routine validation.

Edit `gui/docs_source/`, not generated `gui/docs/`.
`python3 gui/scripts/process_docs.py` requires Typst on PATH and replaces the
generated tree; without Typst it fails immediately. Use `qsTr()` for UI strings;
preserve placeholders. Build `update_translations`, review catalog changes, then
`release_translations` and `SolTrace`; avoid unrelated catalog churn.

## CI, Style, And Evidence

`.github/workflows/CI.yml` checks develop PRs on Ubuntu GCC/Clang, Windows MSVC,
and macOS in Release/RelWithDebInfo, GUI OFF, Embree ON. Its GPU job uses
`ghcr.io/nlr-soltrace/soltrace-build-env:latest` (Ubuntu 24.04, CUDA 13.1,
OptiX 9); build with OptiX ON, GUI OFF, Embree ON, Release, and performance ON.
GPU tests require NVIDIA driver/device, not just headers. Follow root README;
keep compute capability default 75.
`coverage.yml` uses Debug/ENABLE_COVERAGE with both backends, serial CTest,
lcov/Coveralls; do not parallelize coverage tests. `gui-release.yml` tests Python
and packages GUI artifacts on tags/manual dispatch. `create-compiler-image.yml`
publishes the GPU image manually; its Dockerfile requires an external SDK installer.

No lint workflow exists. Follow `.clang-format` (WebKit, 4-space, Allman, 80-column);
`clang-format --dry-run --Werror <changed.cpp>` exposes existing violations.
Format only relevant changes; run `git diff --check`. Preserve schemas,
coordinates, units, seeded randomness, backend parity; extend nearby tests.
CONTRIBUTING also requests SolarPILOT validation for legacy tracing changes.

Trust this guide first, then `AGENTS.local.md` for machine specifics. Search only when information needed for the task is
missing, incomplete, or contradicted by the current code or command results.
