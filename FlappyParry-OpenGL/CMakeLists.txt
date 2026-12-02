cmake_minimum_required(VERSION 3.16)
project(FlappyParryGL C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenGL REQUIRED)

# SDL2: primeiro por pkg-config, depois pelo pacote CMake oficial.
find_package(PkgConfig QUIET)
if (PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET sdl2)
endif ()

if (NOT SDL2_FOUND)
    find_package(SDL2 CONFIG QUIET)
endif ()

if (NOT SDL2_FOUND)
    find_path(SDL2_INCLUDE_DIR NAMES SDL.h PATH_SUFFIXES SDL2)
    find_library(SDL2_LIBRARY NAMES SDL2)
    if (NOT SDL2_INCLUDE_DIR OR NOT SDL2_LIBRARY)
        message(FATAL_ERROR
            "SDL2 nao encontrado.\n"
            "Debian/Ubuntu/Mint: sudo apt install libsdl2-dev libgl1-mesa-dev\n"
            "Fedora: sudo dnf install SDL2-devel mesa-libGL-devel\n"
            "Arch: sudo pacman -S sdl2 mesa")
    endif ()
    set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIR})
    set(SDL2_LIBRARIES ${SDL2_LIBRARY})
endif ()

add_executable(flappy_parry_gl
        src/main.c
        src/jogo.c
        src/demo.c
        src/render.c
        src/desenho.c
        src/texturas.c
        src/fonte.c
        src/audio.c
        src/arquivos.c
        src/ordenacao.c
        src/util.c)

target_include_directories(flappy_parry_gl PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/stb
        ${SDL2_INCLUDE_DIRS})

target_link_libraries(flappy_parry_gl PRIVATE
        OpenGL::GL
        m)

# Prefere os alvos importados quando o pacote CMake do SDL2 estiver presente.
if (TARGET SDL2::SDL2)
    target_link_libraries(flappy_parry_gl PRIVATE SDL2::SDL2)
    if (TARGET SDL2::SDL2main)
        target_link_libraries(flappy_parry_gl PRIVATE SDL2::SDL2main)
    endif ()
else ()
    target_link_libraries(flappy_parry_gl PRIVATE ${SDL2_LIBRARIES})
endif ()

target_compile_options(flappy_parry_gl PRIVATE -Wall -Wextra)

# Copia o sprite para perto do executavel: permite rodar de qualquer pasta.
add_custom_command(TARGET flappy_parry_gl POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:flappy_parry_gl>/assets)
