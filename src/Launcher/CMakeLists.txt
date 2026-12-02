add_executable(zamf
    Src/Main.cpp
)
# whole archives, so the game's static objects and the port's java handlers are kept even though nothing references them
target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Libjson,Bl,Game,Port>")
if(APPLE)
    target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,PortMac>")
endif()
