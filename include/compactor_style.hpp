#pragma once

#include <SFML/System/Time.hpp>
#include <array>
#include <string>
#include <vector>

// The trash compactors of one tileset sheet, read from a text file next to it
// (tileset.png -> tileset.compactors):
//
//   compactor 144 145 148 148   146 147 150 151   152 153 156 157
//             open              closing/opening   closed
//   step_ms 300       time the in-between picture shows, going down and going up
//   closed_ms 1500    time it stays closed before opening again
//
// A compactor is a block of tiles; only a 2x2 part of it changes. Each group of four tiles is
// top left, top right, bottom left, bottom right of that part. The game finds every place in a
// level where the four "open" tiles appear in that arrangement. Tiles of the open picture that
// have the hazard flag (the 148s) are the floor: whatever enters them is destroyed.
struct CompactorDef {
	std::array<int, 4> open;
	std::array<int, 4> middle; // shown while closing and while opening
	std::array<int, 4> closed;
};

class CompactorStyle {
public:
	// False if the file is missing or invalid (invalid ones print why, with the line number).
	bool load(const std::string& path, int tileCount);

	bool empty() const { return m_defs.empty(); }
	const std::vector<CompactorDef>& defs() const { return m_defs; }

	sf::Time step() const { return m_step; }
	sf::Time closedTime() const { return m_closed; }

private:
	std::vector<CompactorDef> m_defs;
	sf::Time m_step = sf::milliseconds(300);
	sf::Time m_closed = sf::milliseconds(1500);
};
