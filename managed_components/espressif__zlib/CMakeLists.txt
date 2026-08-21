# The component archive contains zconf.h.in, while zconf.h is ignored by the
# vendored zlib repository and can therefore disappear after a clean checkout.
# Generate it in the build tree so clean builds do not depend on an ignored
# source-tree file left behind by a previous configure.
set(ZLIB_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${ZLIB_GENERATED_INCLUDE_DIR}")
configure_file(
    "${CMAKE_CURRENT_LIST_DIR}/zlib/zconf.h.in"
    "${ZLIB_GENERATED_INCLUDE_DIR}/zconf.h"
    COPYONLY
)

idf_component_register(
    INCLUDE_DIRS zlib "${ZLIB_GENERATED_INCLUDE_DIR}"
    SRC_DIRS zlib
)

target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-unused-function)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-implicit-int)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-return-type)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-format-extra-args)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-unused-parameter)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-unused-const-variable)
target_compile_options(${COMPONENT_LIB} PRIVATE  -Wno-implicit-fallthrough)

target_compile_definitions(${COMPONENT_LIB} PRIVATE PPM_SUPPORTED)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAVE_MATH_H)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAVE_CTYPE_H)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAVE_UNISTD_H)
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAVE_ERRNO_H)
