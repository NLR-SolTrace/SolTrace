/* stapi_abi.h  --  PLAIN C. Safe to include from C and C++ hosts (SAM, SolarPILOT, ctypes).
 *
 * BOILERPLATE: adapt names to the real stapi_v2.h. Items marked [ASSUMED] are my guesses
 * at your conventions; items marked [ADDED] go beyond what the review asked for.
 *
 * The review (API-10) asked for: "an exported version and struct-size function checked at load".
 * Everything below is a concrete shape for that.
 */
#pragma once

#include <stdint.h>   /* fixed-width types only: uint64_t, not uint_fast64_t (API-8) */
#include "stapi_v2.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Compile-time version: what the HEADER the host compiled against says. ---- */
#define ST_API_VERSION_MAJOR 0
#define ST_API_VERSION_MINOR 1
#define ST_API_VERSION_PATCH 0

/* ABI version: bump on ANY change to a struct layout, enum value meaning, or function
 * signature in the public header. Version numbers above can move without an ABI change;
 * this number cannot. Keep it a bare integer literal: Python parses it from this file. */
#define ST_ABI_VERSION 1

/* Stable IDs for structs that cross the boundary. NEVER renumber; only append. */
typedef enum st_struct_id {
    ST_ABI_INFO                  = 0,
    ARGS_SIMULATION_PARAMETERS   = 1,
    ARGS_OPTICAL_PROPERTIES_FACE = 2,
    ARGS_OPTICAL_PROPERTIES_SET  = 3,
    ARGS_ELEMENT                 = 4,
    ARGS_GEOMETRY                = 5,
    ARGS_SUN                     = 6,
    ARGS_SUN_LOCATION            = 7,
    ARGS_SUN_DATETIME            = 8,
    ARGS_RUNNER_CONFIGURATION    = 9,
    ARGS_RESULTS_DATA            = 10,
    ARGS_GROUP_RESULT            = 11,
    ST_STRUCT_COUNT              /* keep last; C API only, never switch on it */
} st_struct_id_t;

/* ---- Run-time version: what the LOADED LIBRARY says. ---- */
typedef struct st_abi_info {
    uint32_t abi_version;     /* library's ST_ABI_VERSION */
    uint32_t version_major;
    uint32_t version_minor;
    uint32_t version_patch;
    uint32_t pointer_size;    /* sizeof(void*) in the library: catches 32/64-bit mixups */
    uint32_t reserved;        /* always 0 */
} st_abi_info_t;              /* 28 bytes, no padding */

/* Fills *out (up to out->struct_size bytes, so the struct can grow later).
 * Returns 0 on success, non-zero if out is NULL or out->struct_size is too small.
 * [ASSUMED] map the non-zero value onto your st_return_t (INVALID_ARGUMENTS). */
STAPI_V2 st_return_t st_get_abi_info(uint32_t struct_size, st_abi_info_t *out) STAPI_NOEXCEPT;

/* sizeof() of a boundary struct as the LIBRARY compiled it. 0 = unknown id. */
STAPI_V2 st_return_t st_struct_size(uint32_t struct_id, uint64_t *size) STAPI_NOEXCEPT;

/* [ADDED] offsetof() of field `index` (declaration order) of a boundary struct.
 * 0xFFFFFFFFFFFFFFFF = unknown id or index. Catches reordered or retyped fields that keep
 * the total size the same, which a size-only check cannot see. */
STAPI_V2 st_return_t st_struct_field_offset(uint32_t struct_id, uint32_t index, uint64_t *offset) STAPI_NOEXCEPT;

/* ---- Host-side helpers (header-only, no extra link dependency) ---- */

/* Version-level check. Returns st_return_code::SUCCESS if library and header agree, else st_return_code::FAILURE. */
STAPI_V2 st_return_t st_abi_check_version(uint32_t abi_version,
                                          uint32_t api_major,
                                          uint32_t api_minor,
                                          uint32_t pointer_size) STAPI_NOEXCEPT;

#ifdef __cplusplus
}
#endif
