cmake_minimum_required(VERSION 3.20)
project(OpenMCFPS C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<0:>")

include(FetchContent)
set(FETCHCONTENT_QUIET ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_X11 ON CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(enet
    URL https://github.com/lsalzman/enet/archive/refs/tags/v1.3.18.tar.gz
    SOURCE_SUBDIR _none)
FetchContent_MakeAvailable(enet)
file(GLOB ENET_SRC "${enet_SOURCE_DIR}/*.c")
add_library(enet STATIC ${ENET_SRC})
target_include_directories(enet PUBLIC "${enet_SOURCE_DIR}/include")
if(WIN32)
    target_link_libraries(enet PUBLIC ws2_32 winmm)
else()
    target_compile_definitions(enet PRIVATE HAS_FCNTL=1 HAS_POLL=1 HAS_GETADDRINFO=1
        HAS_GETNAMEINFO=1 HAS_INET_PTON=1 HAS_INET_NTOP=1 HAS_MSGHDR_FLAGS=1 HAS_SOCKLEN_T=1)
    find_package(Threads REQUIRED)
endif()

set(SHARED_SRC
    shared/voxel_col.c
    shared/physics.c
    shared/map.c
    shared/sim.c
    shared/weapons.c
    shared/raycast.c)

set(SERVER_CORE_SRC
    server/lag_comp.c
    server/nav.c
    server/bot_ai.c
    server/bomb_ops.c
    server/economy.c
    server/nades.c
    server/combat.c
    server/srv_net.c
    server/plugin_host.c
    server/plugin_bridge.c
    server/game_server.c)

function(cs_target t)
    target_include_directories(${t} PRIVATE "${CMAKE_SOURCE_DIR}/shared")
    if(MSVC)
        target_compile_options(${t} PRIVATE /W3 /utf-8 /D_CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${t} PRIVATE -Wall -Wextra -Wno-unused-parameter)
    endif()
    if(UNIX AND NOT APPLE)
        target_link_libraries(${t} PRIVATE m)
    endif()
endfunction()

add_executable(tinyfps_server server/server_main.c ${SERVER_CORE_SRC} ${SHARED_SRC})
cs_target(tinyfps_server)
target_include_directories(tinyfps_server PRIVATE "${CMAKE_SOURCE_DIR}/server")
target_link_libraries(tinyfps_server PRIVATE enet ${CMAKE_DL_LIBS})

add_executable(tinyfps_bot tools/bot.c ${SHARED_SRC})
cs_target(tinyfps_bot)
target_link_libraries(tinyfps_bot PRIVATE enet)

add_executable(tinyfps
    client/main.c
    client/app_paths.c
    client/win_ime.c
    client/display.c
    client/config.c
    client/custom_map.c
    client/lang.c
    client/font_ui.c
    client/weather.c
    client/shader_water.c
    client/shader_world.c
    client/ui_core.c
    client/ui_main.c
    client/ui_lobby.c
    client/ui_buy.c
    client/ui_skin.c
    client/ui_settings.c
    client/panorama.c
    client/mc_http.c
    client/mc_skin.c
    client/mc_model.c
    client/voxel_mesh.c
    client/gun_defs_a.c
    client/gun_defs_b.c
    client/gun_defs_c.c
    client/gun_inspect.c
    client/gun_models.c
    client/nade_models.c
    client/avatar.c
    client/textures.c
    client/map_props.c
    client/map_skyline.c
    client/mc_inflate.c
    client/mc_jar.c
    client/mc_jar_zip.c
    client/voxel_map.c
    client/map_mesh.c
    client/audio.c
    client/net_client.c
    client/remote_interp.c
    client/fx.c
    client/gc_offline.c
    client/game_client.c
    client/spectator.c
    client/render.c
    client/hud_optics.c
    client/hud_icons.c
    client/hud.c
    client/viewer.c
    server/server_thread.c
    ${SERVER_CORE_SRC}
    ${SHARED_SRC})
cs_target(tinyfps)
target_include_directories(tinyfps PRIVATE "${CMAKE_SOURCE_DIR}/client" "${CMAKE_SOURCE_DIR}/server")
target_link_libraries(tinyfps PRIVATE raylib enet)
if(WIN32)
    target_link_libraries(tinyfps PRIVATE winhttp imm32 comdlg32)
else()
    target_link_libraries(tinyfps PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()
if(APPLE)
    target_link_libraries(tinyfps PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()
if(MSVC)
    target_link_options(tinyfps PRIVATE
        $<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>)
elseif(WIN32)
    target_link_options(tinyfps PRIVATE $<$<NOT:$<CONFIG:Debug>>:-mwindows>)
endif()

if(EXISTS "${CMAKE_SOURCE_DIR}/assets")
    add_custom_command(TARGET tinyfps POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:tinyfps>/assets")
endif()

add_executable(tinyfps_editor
    editor/editor_main.c
    client/app_paths.c
    editor/editor_io.c
    editor/editor_ops.c
    editor/editor_proj.c
    editor/editor_ui.c
    client/win_ime.c
    client/display.c
    client/font_ui.c
    client/ui_core.c
    client/weather.c
    client/shader_water.c
    client/shader_world.c
    client/mc_inflate.c
    client/mc_jar.c
    client/mc_jar_zip.c
    client/voxel_map.c
    client/audio.c)
cs_target(tinyfps_editor)
target_include_directories(tinyfps_editor PRIVATE "${CMAKE_SOURCE_DIR}/client" "${CMAKE_SOURCE_DIR}/editor")
target_link_libraries(tinyfps_editor PRIVATE raylib)
if(WIN32)
    target_link_libraries(tinyfps_editor PRIVATE imm32 comdlg32)
endif()
if(APPLE)
    target_link_libraries(tinyfps_editor PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()
if(MSVC)
    target_link_options(tinyfps_editor PRIVATE
        $<$<NOT:$<CONFIG:Debug>>:/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup>)
elseif(WIN32)
    target_link_options(tinyfps_editor PRIVATE $<$<NOT:$<CONFIG:Debug>>:-mwindows>)
endif()
