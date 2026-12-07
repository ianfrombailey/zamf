file(GLOB GAME_SOURCES CONFIGURE_DEPENDS *.cpp bloo/*.cpp)
add_library(Game STATIC ${GAME_SOURCES})
target_include_directories(Game PUBLIC . bloo)
target_link_libraries(Game PUBLIC Bl Android)
