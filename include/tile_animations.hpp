#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>
#include <vector>

// One animated tile: while the level shows `tile` of the tileset, the game draws
// these frames from the animation picture instead.
struct TileAnimation {
	int tile = 0;            // tile id of the tileset sheet this animation replaces
	int frameMs = 200;       // how long each frame is shown
	std::vector<int> frames; // tiles of the animation picture, 0 = the top one
};

// The animations of one tileset sheet, read from a text file next to it
// (tileset.png -> tileset.anims):
//
//   image animtiles.png      <- picture with the frames: one tile per row, 24 px wide
//   anim 66 200 0 1 2 3      <- anim <tile> <ms per frame> <frame> <frame> ...
//   # comments and blank lines are ignored
//
// Adding an animation = adding frames at the bottom of the picture and one
// "anim" line. No code changes.
class TileAnimations {
public:
	// False if the file is missing or invalid (invalid ones print why, with the line number).
	// tileSize / tileCount belong to the tileset sheet the animations are for.
	bool load(const std::string& path, const std::string& imageDir, sf::Vector2u tileSize, int tileCount);

	bool empty() const { return m_byTile.empty(); }
	const TileAnimation* find(int tile) const; // nullptr if that tile is not animated

	const sf::Texture& texture() const { return m_texture; }
	int frameCount() const { return m_frameCount; }
	sf::IntRect frameRect(int frame) const;

private:
	sf::Texture m_texture;
	sf::Vector2u m_tileSize{24, 24};
	int m_frameCount = 0;
	std::unordered_map<int, TileAnimation> m_byTile;
};
