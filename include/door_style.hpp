#pragma once

#include <SFML/System/Time.hpp>
#include <array>
#include <string>
#include <vector>

#include "level.hpp" // DoorShape, DoorLock

// How the doors of one tileset sheet look and how fast they move, read from a
// text file next to the sheet (tileset.png -> tileset.doors):
//
//   frame h 0 80 81 82       frame <h|v|e> <n> <tile> <tile> <tile>
//   frame h 1 84 85 86         one picture of a door. A door is three tiles: left, middle, right
//   ...                        (h = horizontal, e = elevator, also horizontal), or top, middle,
//                              bottom (v = vertical). Frame 0 = closed, the last frame = open.
//   lock h red 82 92         lock <h|v> <red|green|blue> <tile> <replacement>
//                              a door that needs that key card shows <replacement> wherever the
//                              picture has <tile> (the key symbol on a wall piece)
//   step_ms 85               time between two pictures while opening or closing
//   hold_ms 500              how long a door stays open after the last person left
//   retry_ms 580             wait before trying to close again when something is in the way
//
// Horizontal and vertical doors are required (at least 2 frames each); elevator doors are optional.
class DoorStyle {
public:
	using Frame = std::array<int, 3>;

	// False if the file is missing or invalid (invalid ones print why, with the line number).
	bool load(const std::string& path, int tileCount);

	bool empty() const { return m_frames[0].empty(); }
	bool has(DoorShape shape) const { return frameCount(shape) >= 2; }
	int frameCount(DoorShape shape) const { return static_cast<int>(m_frames[static_cast<int>(shape)].size()); }

	// Picture n of a door. `lock` is the key card the door still needs (None once opened):
	// its symbol replaces the matching wall piece.
	Frame frame(DoorShape shape, DoorLock lock, int n) const;

	sf::Time step() const { return m_step; }
	sf::Time hold() const { return m_hold; }
	sf::Time retry() const { return m_retry; }

private:
	struct Swap {
		int from = -1; // -1 = no swap
		int to = -1;
	};

	std::vector<Frame> m_frames[kDoorShapeCount];
	Swap m_swaps[kDoorShapeCount][4]; // [shape][DoorLock]
	sf::Time m_step = sf::milliseconds(85);
	sf::Time m_hold = sf::milliseconds(500);
	sf::Time m_retry = sf::milliseconds(580);
};
