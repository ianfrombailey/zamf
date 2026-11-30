add_executable(zamf
    Src/Main.cpp
)
# whole archives, so the game's static objects are kept even though nothing references them
target_link_libraries(zamf PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,Common,Android,Libjson,Bl,Game>")
