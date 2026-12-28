# Directory for building second version of SolTrace API, stapi_v2.

### Build

Expects SolTrace with `SOLTRACE_BUILD_API="ON"` to be built and compiled before building the wheel.
The bindings are not relient on the python interpreter, but the wheel is platform dependent because the shared libraries are shipped. 
Need build dependancies, [build](https://build.pypa.io/en/stable/) and [hatchling](https://hatch.pypa.io/1.13/), run `pip install build hatchling`.
In `SolTrace/api/pysoltrace`, run `py -m build --wheel --outdir ..\dist\`.
For `nvsoltrace`, expects SolTrace to be built with `SOLTRACE_BUILD_OPTIX_SUPPORT="ON`. In `SolTrace/api/nvsoltrace`, run `py -m build --wheel --outdir ..\dist\`.

Uses `pyproject.toml` build the wheel. "A wheel is a ZIP-format archive with a specially formatted file name and the .whl extension." ([see here for more](https://packaging.python.org/en/latest/specifications/binary-distribution-format/)). Once built, a path is set for searching for ptx files to a temporary directory. Rebuilding the SolTrace locally will set that to the typical build path again.

Note:
View wheel contents on Windows: `Add-Type -A "System.IO.Compression.FileSystem"; [IO.Compression.ZipFile]::OpenRead("C:\abs\path\to\SolTrace\api\dist\pysoltrace-0.0.0-py3-none-win_amd64.whl").Entries.FullName`
Linux: unzip -l pysoltrace-0.0.0-py3-none-manylinux.whl

View dll contents on Windows in Developer PowerShell: `dumpbin /exports stapi_v2.dll`

### C API Guarantees

1. No C++ exception propagates to the caller (noexcept).
2. Result arrays are bounded by a caller-supplied capacity. Too small returns ST_RC_RESULT_CAPACITY_TOO_SMALL. st_get_sun (user-defined sun): npoints must equal the stored count, else ST_RC_INVALID_ARGUMENTS.
3. A rejected optic or element add leaves counts and the id output unchanged.
4. Reporting before running returns an error, not data.
5. An unavailable runner falls back with a warning code.
6. ABI: hosts can verify version, pointer size, struct sizes and field offsets. st_get_abi_info accepts struct_size >= 4 and does not write past it. Unknown struct ids or field indexes are rejected.
