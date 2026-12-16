cmake_minimum_required(VERSION 3.16)
project(brickblaster_editor VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
include(FetchContent)
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)
endif()
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
# F12 belongs to EDITOR.ASM (save), not raylib's automatic screenshot hook.
set(CUSTOMIZE_BUILD ON CACHE BOOL "" FORCE)
set(SUPPORT_SCREEN_CAPTURE OFF CACHE BOOL "" FORCE)
set(SUPPORT_GIF_RECORDING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.0 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(raylib)

add_library(editor_document src/document.c)
target_include_directories(editor_document PUBLIC src)
add_library(blaster_engine STATIC
    engine/game.c engine/ball.c engine/brick.c engine/brick_visual.c engine/collision.c
    engine/powerup.c engine/monster.c engine/paddle.c engine/level.c
    engine/asm_random.c engine/demo.c engine/audio.c engine/hiscore.c
    engine/settings.c engine/font.c engine/i18n.c engine/assets.c engine/draw.c)
target_include_directories(blaster_engine PUBLIC engine)
target_link_libraries(blaster_engine PUBLIC raylib)
if(UNIX)
    target_link_libraries(blaster_engine PUBLIC m)
endif()
add_executable(brickblaster-editor src/main.c src/playtest.c)
target_link_libraries(brickblaster-editor PRIVATE editor_document blaster_engine)
add_custom_command(TARGET brickblaster-editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:brickblaster-editor>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/reference/Blaster.cfg"
        "$<TARGET_FILE_DIR:brickblaster-editor>/assets/Blaster.cfg")
include(CTest)
if(BUILD_TESTING AND NOT EMSCRIPTEN)
    add_executable(editor_tests tests/test_editor.c src/playtest.c)
    target_link_libraries(editor_tests PRIVATE editor_document blaster_engine)
    add_executable(engine_parity_tests tests/test_engine_parity.c)
    target_link_libraries(engine_parity_tests PRIVATE blaster_engine)
    add_test(NAME engine_parity COMMAND engine_parity_tests)
    set_tests_properties(engine_parity PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:brickblaster-editor>")
    if(MSVC)
        target_compile_options(editor_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(editor_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME editor_document_and_playtest COMMAND editor_tests
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels/Blaster.lv0"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels/Blaster.lv1"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/levels/blaster.lv2")
    set_tests_properties(editor_document_and_playtest PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:brickblaster-editor>")
endif()

if(EMSCRIPTEN)
    set_target_properties(brickblaster-editor PROPERTIES SUFFIX ".js")
    set(WEB_PACK "${CMAKE_CURRENT_BINARY_DIR}/web-pack")
    file(MAKE_DIRECTORY "${WEB_PACK}")
    file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/assets/" DESTINATION "${WEB_PACK}")
    configure_file(reference/Blaster.cfg "${WEB_PACK}/Blaster.cfg" COPYONLY)
    target_link_options(brickblaster-editor PRIVATE
        "-sUSE_GLFW=3" "-sALLOW_MEMORY_GROWTH=1" "-sINITIAL_MEMORY=67108864"
        "-sSTACK_SIZE=4194304" "-sFORCE_FILESYSTEM=1"
        "-sEXPORTED_RUNTIME_METHODS=['FS','ccall','HEAPF32']" "-sENVIRONMENT=web"
        "--preload-file" "${WEB_PACK}@/assets")
    foreach(name index.html editor.js style.css community.js community-config.js game-link.js)
        configure_file("web/${name}" "${name}" COPYONLY)
    endforeach()
endif()
