cmake_minimum_required(VERSION 3.13)
project(/*@APP_NAME@*/ C)
add_application(/*@APP_NAME@*/ md_main.c mac_music.c mac_songio.c md_art.c md_sequencer.c md_songfile.c song_data.c
    tunedeck.r songs.r)
target_include_directories(/*@APP_NAME@*/ PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(/*@APP_NAME@*/ PRIVATE -O2 -ffunction-sections -include mac_compat.h)
# The DOS tracker's song loader reads the songs from the application's resources.
set_source_files_properties(md_songfile.c PROPERTIES COMPILE_FLAGS "-include mac_songio.h")
set_target_properties(/*@APP_NAME@*/ PROPERTIES
    LINK_FLAGS "-Wl,-gc-sections -Wl,--mac-single"
)

