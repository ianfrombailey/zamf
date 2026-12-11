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
    Game/PortFrame.cpp
    Game/PortPad.cpp
    Game/PortSave.cpp
    Game/PortStatus.cpp
    Game/PortAchievements.cpp
    Server/PortServer.cpp
    Social/Social.cpp
    Net/Link.cpp
)
target_include_directories(Port PUBLIC Inc)
find_package(ZLIB REQUIRED)
target_link_libraries(Port PUBLIC Common Android Libjson ZLIB::ZLIB)
# some of these read game headers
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

if(VITA)
    add_library(PortVita STATIC
        Vita/VitaApp.cpp
        Vita/VitaFriends.cpp
        Vita/VitaGles.cpp
        Vita/VitaHeap.cpp
        Vita/VitaInput.cpp
        Vita/VitaInstall.cpp
        Vita/VitaLog.cpp
        Vita/VitaPointer.cpp
        Vita/VitaSound.cpp
        Vita/VitaTrophies.cpp
        Audio/Mp3.cpp
        Net/Posix.cpp
    )
    target_include_directories(PortVita PRIVATE Audio)
    target_link_libraries(PortVita PUBLIC Port)
    # the sdk's own structs are built with short enums
    target_compile_options(PortVita PRIVATE -fshort-enums)
endif()
