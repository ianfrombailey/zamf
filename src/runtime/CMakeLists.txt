# the runtime library linked into libzamf1.so (libgcc, libm, gnustl, libsupc++), all inside namespace zamf_rt
file(GLOB RUNTIME_SOURCES CONFIGURE_DEPENDS *.cpp)
add_library(Runtime STATIC ${RUNTIME_SOURCES})
target_include_directories(Runtime PUBLIC .)
target_link_libraries(Runtime PUBLIC Common)
