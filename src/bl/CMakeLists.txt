file(GLOB BL_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(Bl STATIC ${BL_SOURCES})
target_include_directories(Bl PUBLIC inc)
find_package(ZLIB REQUIRED)
target_link_libraries(Bl PUBLIC Common Libjson Android ZLIB::ZLIB)
# the port's in-process server, which bl_http calls instead of the network
target_include_directories(Bl PRIVATE ${CMAKE_SOURCE_DIR}/src/Port/Inc)
