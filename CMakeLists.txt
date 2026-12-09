cmake_minimum_required(VERSION 3.10)
project(PETSCII_sequel)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 REQUIRED COMPONENTS graphics window system)

include_directories(include)

add_executable(petscii_sequel
	src/main.cpp
	src/main_menu.cpp
	src/game.cpp
	src/tile_map.cpp
	src/player.cpp
	src/bitmap_font.cpp
	src/level_loader.cpp
	src/level_selector.cpp
	src/level_editor.cpp
)

target_link_libraries(petscii_sequel sfml-graphics sfml-window sfml-system)
