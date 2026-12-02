# the neutral port layer: the host jni, the java side in c++, the android libraries the game links against.
add_library(Port STATIC
    Jni/HostJni.cpp
    Java/BlammoRenderer.cpp
    Java/JavaUtil.cpp
    Android/Asset.cpp
    Android/OpenSLES.cpp
    Android/OpenSSL.cpp
    Game/PortGame.cpp
    Server/PortServer.cpp
)
target_include_directories(Port PUBLIC Inc)
target_link_libraries(Port PUBLIC Common Android)

if(APPLE)
    enable_language(OBJCXX)
    add_library(PortMac STATIC
        Mac/MacApp.mm
        Mac/MacGles.cpp
        Mac/MacSound.cpp
    )
    target_link_libraries(PortMac PUBLIC Port "-framework Cocoa" "-framework OpenGL" "-framework AudioToolbox")
    target_compile_definitions(PortMac PRIVATE GL_SILENCE_DEPRECATION ZAMF_DEV_ASSETS="${CMAKE_SOURCE_DIR}/game/assets")
    target_compile_options(PortMac PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
endif()
