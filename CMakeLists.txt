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
if(VITA)
    # the decomp puns between types, and gcc drops stores made before an object's lifetime starts
    add_compile_options(-fno-strict-aliasing -fno-lifetime-dse -fno-delete-null-pointer-checks -fno-math-errno)
    # enums are ints in the android abi; this compiler makes them as small as they fit
    add_compile_options(-fno-short-enums)
    add_link_options(-Wl,--no-enum-size-warning)
    # newlib declares its bsd and posix functions only with this
    add_compile_definitions(_GNU_SOURCE)
    # line numbers for crash dumps (they stay in the elf), and source paths from the repo's root
    add_compile_options(-g1 -ffile-prefix-map=${CMAKE_SOURCE_DIR}/=)
endif()

add_subdirectory(src/Common)
add_subdirectory(src/Android)
add_subdirectory(src/libjson)
# the decompiled runtime library is not linked into the game
if(NOT VITA)
    add_subdirectory(src/runtime)
endif()
add_subdirectory(src/bl)
add_subdirectory(src/game)
add_subdirectory(src/Port)
add_subdirectory(src/Launcher)
