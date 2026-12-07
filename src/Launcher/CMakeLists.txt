add_executable(zamf
    Src/Main.cpp
)
# whole archives, so the game's static objects and the port's java handlers are kept even though nothing references them
if(VITA)
    include("${VITASDK}/share/vita.cmake" REQUIRED)
    target_include_directories(zamf PRIVATE ${CMAKE_SOURCE_DIR}/src/Port/Inc)
    target_link_libraries(zamf PRIVATE
        -Wl,--whole-archive
        $<TARGET_FILE:Common> $<TARGET_FILE:Libjson> $<TARGET_FILE:Bl> $<TARGET_FILE:Game> $<TARGET_FILE:Port> $<TARGET_FILE:PortVita>
        -Wl,--no-whole-archive
        vitaGL vitashark SceShaccCgExt mathneon taihen_stub SceShaccCg_stub SceKernelDmacMgr_stub SceGxm_stub
        SceDisplay_stub SceCommonDialog_stub SceIme_stub SceAppMgr_stub SceAppUtil_stub SceCtrl_stub SceTouch_stub
        SceAudio_stub ScePower_stub SceSysmodule_stub SceRtc_stub SceNet_stub SceNetCtl_stub SceNpTrophy_stub z m
        # whole, so libstdc++ sees pthread and its threads and mutexes work instead of being no-ops
        -Wl,--whole-archive pthread -Wl,--no-whole-archive)
    add_dependencies(zamf Common Libjson Bl Game Port PortVita)
    # stdout and stderr go to the port's log (VitaLog.cpp), some gl calls through VitaGles.cpp; the headroom is for the sce data vita-elf-create adds after
    # the code
    target_link_options(zamf PRIVATE -Wl,--wrap=_write_r -Wl,--wrap=glPixelStorei
        -Wl,--wrap=glTexSubImage2D -Wl,--wrap=glDrawElements -Wl,--wrap=glCompileShader -Wl,--wrap=malloc -Wl,--defsym,__sce_headroom=0x2000)
    # the larger memory budget: 365 MB of main memory instead of 256
    set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
    vita_create_self(eboot.bin zamf UNSAFE)
    # bubble and livearea, palette pngs as the vita requires
    set(LIVEAREA ${CMAKE_SOURCE_DIR}/src/Port/Vita/LiveArea)
    # the events' packs, and every shader compiled (from vita3k, which runs the real compiler; a change to shader text
    # needs new ones)
    set(DATA_VPK)
    file(GLOB_RECURSE PACK_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}/game/packs ${CMAKE_SOURCE_DIR}/game/packs/*.blpk
        ${CMAKE_SOURCE_DIR}/game/packs/*.json)
    foreach(Name ${PACK_FILES})
        list(APPEND DATA_VPK FILE ${CMAKE_SOURCE_DIR}/game/packs/${Name} packs/${Name})
    endforeach()
    set(SHADERS ${CMAKE_SOURCE_DIR}/src/Port/Vita/Shaders)
    file(GLOB_RECURSE SHADER_FILES CONFIGURE_DEPENDS RELATIVE ${SHADERS} ${SHADERS}/*.gxp)
    foreach(Name ${SHADER_FILES})
        list(APPEND DATA_VPK FILE ${SHADERS}/${Name} shaders/${Name})
    endforeach()
    vita_create_vpk(zamf.vpk ZAMF00001 eboot.bin VERSION 01.00 NAME "Zombies Ate My Friends"
        ${DATA_VPK}
        FILE ${LIVEAREA}/icon0.png sce_sys/icon0.png
        FILE ${LIVEAREA}/bg.png sce_sys/livearea/contents/bg.png
        FILE ${LIVEAREA}/startup.png sce_sys/livearea/contents/startup.png
        FILE ${LIVEAREA}/template.xml sce_sys/livearea/contents/template.xml
        FILE ${CMAKE_SOURCE_DIR}/src/Port/Vita/Trophy/TROPHY.TRP sce_sys/trophy/ZAMF00001_00/TROPHY.TRP)
    return()
endif()
target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Libjson,Bl,Game,Port>")
if(APPLE)
    target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,PortMac>")
endif()
