if(NOT IS_DIRECTORY "${EXAMPLES_SOURCE}" OR
   NOT IS_ABSOLUTE "${EXAMPLES_DEST}" OR
   NOT "${EXAMPLES_DEST}" MATCHES "/examples$" OR
   "${EXAMPLES_SOURCE}" STREQUAL "${EXAMPLES_DEST}")
    message(FATAL_ERROR "Invalid source or destination for bundled examples")
endif()

file(GLOB_RECURSE bundled_files LIST_DIRECTORIES false
    RELATIVE "${EXAMPLES_DEST}" "${EXAMPLES_DEST}/*")
foreach(path IN LISTS bundled_files)
    if(NOT EXISTS "${EXAMPLES_SOURCE}/${path}" OR path MATCHES "(^|/)\\.DS_Store$")
        file(REMOVE "${EXAMPLES_DEST}/${path}")
    endif()
endforeach()

file(COPY "${EXAMPLES_SOURCE}/" DESTINATION "${EXAMPLES_DEST}"
    PATTERN ".DS_Store" EXCLUDE)
