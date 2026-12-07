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
        SceAudio_stub ScePower_stub SceSysmodule_stub SceRtc_stub SceNet_stub SceNetCtl_stub z m
        # whole, so libstdc++ sees pthread and its threads and mutexes work instead of being no-ops
        -Wl,--whole-archive pthread -Wl,--no-whole-archive)
    add_dependencies(zamf Common Libjson Bl Game Port PortVita)
    # stdout and stderr go to the port's log (VitaLog.cpp), three gl calls through VitaGles.cpp; the headroom is for the sce data vita-elf-create adds after
    # the code
    target_link_options(zamf PRIVATE -Wl,--wrap=_write_r -Wl,--wrap=glPixelStorei
        -Wl,--wrap=glTexSubImage2D -Wl,--wrap=glDrawElements -Wl,--defsym,__sce_headroom=0x2000)
    # the larger memory budget: 365 MB of main memory instead of 256
    set(VITA_MKSFOEX_FLAGS "${VITA_MKSFOEX_FLAGS} -d ATTRIBUTE2=12")
    vita_create_self(eboot.bin zamf UNSAFE)
    # bubble and livearea, palette pngs as the vita requires
    set(LIVEAREA ${CMAKE_SOURCE_DIR}/src/Port/Vita/LiveArea)
    vita_create_vpk(zamf.vpk ZAMF00001 eboot.bin VERSION 01.00 NAME "Zombies Ate My Friends"
        FILE ${LIVEAREA}/icon0.png sce_sys/icon0.png
        FILE ${LIVEAREA}/bg.png sce_sys/livearea/contents/bg.png
        FILE ${LIVEAREA}/startup.png sce_sys/livearea/contents/startup.png
        FILE ${LIVEAREA}/template.xml sce_sys/livearea/contents/template.xml)
    return()
endif()
target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Libjson,Bl,Game,Port>")
if(APPLE)
    target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,PortMac>")
endif()
