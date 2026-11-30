file(GLOB BL_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(Bl STATIC ${BL_SOURCES})
target_include_directories(Bl PUBLIC inc)
target_link_libraries(Bl PUBLIC Common Libjson)
