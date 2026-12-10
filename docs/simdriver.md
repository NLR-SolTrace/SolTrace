# `simdriver` command-line tool

`simdriver` loads a SolTrace model, runs a ray-tracing simulation, and can
write ray records as CSV and grouped results as JSON. It accepts current
simulation JSON files and legacy `.stinput` files.

## Build

From the repository root, configure and build the target:

```sh
cmake -S . -B build \
    -DSOLTRACE_BUILD_GUI=OFF \
    -DSOLTRACE_BUILD_TESTS=OFF
cmake --build build --target simdriver
```

The executable is created in the generated build tree; its exact path depends
on the CMake generator. The native runner is used by default. To enable the
optional Embree or OptiX runner, configure with
`-DSOLTRACE_BUILD_EMBREE_SUPPORT=ON` or `-DSOLTRACE_BUILD_OPTIX_SUPPORT=ON`
and provide that backend's prerequisites. See the [build instructions in the
repository README](../README.md) for backend details.

## Usage

```text
simdriver <input.json|input.stinput> [<output-base>] [options]
```

The input file must have a `.json` or `.stinput` extension. Unless
`--no-output` or `--no-csv` is given, provide an output base name without an
extension. Depending on the reporting level, output files use `.csv` and/or
`.json` extensions.

Examples:

```sh
simdriver examples/model.json results --threads 4 --rays 100000
simdriver examples/model.json --no-output
simdriver examples/model.json results --level 1
```

The first example traces with the native runner and writes ray records to
`results.csv`. The second runs without retrieving or writing results. The
third requests grouped counts and writes `results.json`; grouped reporting
requires groups to be configured in the model.

## Options

| Option | Behavior |
|---|---|
| `--threads <n>` | Set the thread count for the native or Embree runner. The default is 1. |
| `--rays <n>` | Override the model's ray count. The maximum generated-ray limit is set to 100 times this count. |
| `--level <n>` | Select result reporting: `0` for ray records (default), `1` for grouped counts, or `2` for both. Grouped counts require model groups. |
| `--no-output` | Skip result retrieval and all result-file output. |
| `--no-csv` | Retrieve results but skip CSV output. Grouped JSON output may still be written if requested by the reporting level. |
| `--embree` | Request the Embree runner. It requires a build with `SOLTRACE_BUILD_EMBREE_SUPPORT=ON`; otherwise the tool warns and uses the native runner. |
| `--optix` | Request the OptiX runner. It requires a build with `SOLTRACE_BUILD_OPTIX_SUPPORT=ON`; otherwise the tool warns and uses the native runner. |
| `-v`, `--verbose` | Enable verbose logging in the OptiX runner. |
| `-t`, `--timing` | Enable OptiX timing logging. |

Invalid extensions, unknown options, invalid option values, input failures,
runner failures, and output failures are reported and cause a nonzero exit
status.
