file(GLOB ANDROID_SOURCES CONFIGURE_DEPENDS Src/*.cpp)
add_library(Android STATIC ${ANDROID_SOURCES})
target_include_directories(Android PUBLIC Inc)
target_link_libraries(Android PUBLIC Common)
