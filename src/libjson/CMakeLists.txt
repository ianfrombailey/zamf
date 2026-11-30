file(GLOB LIBJSON_SOURCES CONFIGURE_DEPENDS *.cpp)
add_library(Libjson STATIC ${LIBJSON_SOURCES})
target_include_directories(Libjson PUBLIC .)
target_link_libraries(Libjson PUBLIC Common)
