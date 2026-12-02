# the neutral port layer: the host jni, the java side in c++, the android libraries the game links against.
add_library(Port STATIC
    Jni/HostJni.cpp
    Java/BlammoRenderer.cpp
    Java/JavaUtil.cpp
    Java/PlayGameServices.cpp
    Android/Asset.cpp
    Android/OpenSLES.cpp
    Android/OpenSSL.cpp
    Game/PortGame.cpp
    Game/PortConfig.cpp
    Game/PortDev.cpp
    Server/PortServer.cpp
    Social/Social.cpp
    Net/Link.cpp
)
target_include_directories(Port PUBLIC Inc)
find_package(ZLIB REQUIRED)
target_link_libraries(Port PUBLIC Common Android Libjson ZLIB::ZLIB)
# PortDev.cpp reads game headers
target_link_libraries(Port PRIVATE Game)

if(APPLE)
    enable_language(OBJCXX)
    add_library(PortMac STATIC
        Mac/MacApp.mm
        Mac/MacGles.cpp
        Mac/MacSound.cpp
        Net/Posix.cpp
    )
    target_link_libraries(PortMac PUBLIC Port "-framework Cocoa" "-framework OpenGL" "-framework AudioToolbox")
    target_compile_definitions(PortMac PRIVATE GL_SILENCE_DEPRECATION ZAMF_DEV_ASSETS="${CMAKE_SOURCE_DIR}/game/assets")
    target_compile_options(PortMac PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
endif()
