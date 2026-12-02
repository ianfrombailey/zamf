cmake_minimum_required(VERSION 3.20)
project(zamf CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof)
    # arm's char is unsigned; the host must match
    add_compile_options(-funsigned-char)
endif()

add_subdirectory(src/Common)
add_subdirectory(src/Android)
add_subdirectory(src/libjson)
add_subdirectory(src/runtime)
add_subdirectory(src/bl)
add_subdirectory(src/game)
add_subdirectory(src/Port)
add_subdirectory(src/Launcher)
