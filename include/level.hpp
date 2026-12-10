#pragma once

#include <SFML/System/Vector2.hpp>
#include <string>
#include <vector>

// A level: a rectangular tile grid, exactly one player start, and any number
// of robots and secrets. Several things can share a square (a square can hold
// the player and also a secret or a robot).
//
// File format (extends the old plain-grid format, old files still load):
//
//   205 205 205 205          <- tile rows, space separated, all the same length
//   205   9   9 205
//   205 205 205 205
//   player 1 1               <- exactly one (missing = warning, defaults to 1 1)
//   robot  2 1 [type]        <- zero or more
//   secret 1 1 [type]        <- zero or more
//   # comment lines and blank lines are ignored
class Level {
public:
	enum class PlacementKind { Robot, Secret };

	struct Placement {
		PlacementKind kind = PlacementKind::Robot;
		sf::Vector2i pos;
		int type = 0;
	};

	static Level blank(int width, int height, int fillTile);

	// Returns false (and prints why, with the line number) if the file is
	// missing or invalid. On failure *this is left untouched.
	// tileCount is the number of tiles in the tileset; ids must be below it.
	bool load(const std::string& path, int tileCount);
	bool save(const std::string& path) const;

	int width() const { return m_width; }
	int height() const { return m_height; }
	bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < m_width && y < m_height; }

	int  tile(int x, int y) const;
	void setTile(int x, int y, int id);

	// Out of bounds counts as solid, so callers need no bounds checks.
	bool isSolid(int x, int y) const;

	sf::Vector2i playerStart() const { return m_playerStart; }
	void setPlayerStart(sf::Vector2i pos) { m_playerStart = pos; }

	const std::vector<Placement>& placements() const { return m_placements; }
	void addPlacement(const Placement& p) { m_placements.push_back(p); }
	std::vector<Placement> placementsAt(int x, int y) const;

private:
	int m_width = 0;
	int m_height = 0;
	std::vector<int> m_tiles; // row-major, m_width * m_height
	sf::Vector2i m_playerStart{1, 1};
	std::vector<Placement> m_placements;
};
