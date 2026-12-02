# the android platform headers the game is built against; the port layer (src/Port) implements them.
add_library(Android INTERFACE)
target_include_directories(Android INTERFACE Inc)
