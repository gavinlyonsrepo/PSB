#pragma once

#include <array>

// What each tile id means for gameplay. This replaces the magic "205" that was
// hardcoded in Player. Add more flags (pushable, hazard, door...) here later.
namespace tile_props {

constexpr int kMaxTiles = 256;

constexpr std::array<bool, kMaxTiles> makeSolidTable() {
	std::array<bool, kMaxTiles> t{};
	t[205] = true; // wall
	// TODO: mark every other blocking tile (walls, crates, doors...) here
	return t;
}

inline constexpr std::array<bool, kMaxTiles> kSolid = makeSolidTable();

inline bool isSolid(int id) {
	return id >= 0 && id < kMaxTiles && kSolid[id];
}

} // namespace tile_props
