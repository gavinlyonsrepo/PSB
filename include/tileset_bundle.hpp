#pragma once

#include <string>

#include "tile_properties.hpp"
#include "tileset.hpp"

// One tileset sheet with its gameplay flags. Owned and cached by App, so the
// game and the editor share the same instance (flags edited in the editor are
// immediately what the game uses).
struct TilesetBundle {
	std::string file;      // e.g. "tileset.png" (relative to assets/tileset)
	std::string propsPath; // e.g. ".../assets/tileset/tileset.props"
	Tileset tileset;
	TileProperties props;
};
