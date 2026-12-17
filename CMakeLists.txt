cmake_minimum_required(VERSION 3.10)
project(PETSCII_sequel)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pin to SFML 2.x: SFML 3 changes the API (events, sf::Quads, etc.)
find_package(SFML 2.6 REQUIRED COMPONENTS graphics window system)

add_executable(petscii_sequel
	src/main.cpp
	src/app.cpp
	src/main_menu.cpp
	src/game.cpp
	src/level.cpp
	src/tileset.cpp
	src/tile_map.cpp
	src/tile_properties.cpp
	src/player.cpp
	src/bitmap_font.cpp
	src/level_editor.cpp
	src/splash.cpp
	src/hud.cpp
	src/virtual_screen.cpp
	src/end_screen.cpp
	src/tile_animations.cpp 
	src/animated_tiles.cpp
	src/doors.cpp
	src/door_style.cpp
	src/robots.cpp 
	src/sprite_sheet.cpp
	src/objects.cpp
	src/object_set.cpp
	src/compactors.cpp
	src/compactor_style.cpp
)

target_include_directories(petscii_sequel PRIVATE include)
target_compile_options(petscii_sequel PRIVATE -Wall -Wextra)
target_compile_definitions(petscii_sequel PRIVATE
	PSB_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/")
target_link_libraries(petscii_sequel PRIVATE sfml-graphics sfml-window sfml-system)
