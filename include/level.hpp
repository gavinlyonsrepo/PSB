#pragma once

#include <SFML/System/Vector2.hpp>
#include <string>
#include <utility>
#include <vector>

class TileProperties;

enum class RobotType { Hover, Roller, Evil };
enum class Patrol { NorthSouth, WestEast }; // hover and roller bots move like a rook along one axis
enum class SecretType { Emp, Magnet, Medkit, Bomb, Ammo };

inline constexpr int kRobotTypeCount = 3;
inline constexpr int kSecretTypeCount = 5;

// File names: hover roller evil / ns we / emp magnet medkit bomb ammo
const char* toString(RobotType type);
const char* toString(Patrol patrol);
const char* toString(SecretType type);
bool fromString(const std::string& text, RobotType& out);
bool fromString(const std::string& text, Patrol& out);
bool fromString(const std::string& text, SecretType& out);

struct Robot {
	RobotType type = RobotType::Hover;
	Patrol patrol = Patrol::NorthSouth; // ignored by evil bots
	sf::Vector2i pos;
};

struct Secret {
	SecretType type = SecretType::Medkit;
	sf::Vector2i pos;
};

// A level: a name, the tileset it uses, a rectangular tile grid, exactly one
// player start, robots and secrets. One robot and one secret per square at
// most, but the player, a robot and a secret may share a square.
//
// File format. Tile rows are plain numbers, every other line starts with a
// word. Word lines may appear anywhere in the file.
//
//   tileset tileset.png      <- sheet in assets/tileset (default tileset.png)
//   name The Dark Corridor   <- optional, shown in the menu (default: file name)
//   205 205 205 205          <- tile rows, space separated, all the same length
//   205   9   9 205
//   205 205 205 205
//   player 1 1               <- exactly one (missing = warning, defaults to 1 1)
//   robot hover 2 1 ns       <- type x y [ns|we], zero or more
//   secret medkit 1 1        <- type x y, zero or more
//   # comment lines and blank lines are ignored
//
// A future multi-floor level will start a new floor with a "floor <n>" line;
// everything before the first one is the ground floor.
class Level {
public:
	static constexpr const char* kDefaultTileset = "tileset.png";

	static Level blank(int width, int height, int fillTile);

	// Cheap: reads only the "name" line (for menus).
	// Returns fallback if the file has no name or can't be read.
	static std::string readName(const std::string& path, const std::string& fallback);

	// Returns false (and prints why, with the line number) if the file is
	// missing or invalid. On failure *this is left untouched.
	// Tile ids are not checked against a sheet here: use maxTileId().
	bool load(const std::string& path);
	// Keeps the previous file as <path>.bak
	bool save(const std::string& path) const;

	const std::string& name() const { return m_name; }
	void setName(std::string name) { m_name = std::move(name); }

	const std::string& tilesetFile() const { return m_tilesetFile; }
	void setTilesetFile(std::string file) { m_tilesetFile = std::move(file); }

	int width() const { return m_width; }
	int height() const { return m_height; }
	bool inBounds(int x, int y) const { return x >= 0 && y >= 0 && x < m_width && y < m_height; }

	int  tile(int x, int y) const;
	void setTile(int x, int y, int id);
	int  maxTileId() const; // -1 for an empty level

	// Out of bounds counts as solid, so callers need no bounds checks.
	bool isSolid(int x, int y, const TileProperties& props) const;

	sf::Vector2i playerStart() const { return m_playerStart; }
	void setPlayerStart(sf::Vector2i pos) { m_playerStart = pos; }

	const std::vector<Robot>& robots() const { return m_robots; }
	const Robot* robotAt(int x, int y) const;
	void setRobot(const Robot& robot);   // replaces any robot on that square
	bool removeRobotAt(int x, int y);    // true if there was one

	const std::vector<Secret>& secrets() const { return m_secrets; }
	const Secret* secretAt(int x, int y) const;
	void setSecret(const Secret& secret); // replaces any secret on that square
	bool removeSecretAt(int x, int y);

private:
	std::string m_name;
	std::string m_tilesetFile = kDefaultTileset;
	int m_width = 0;
	int m_height = 0;
	std::vector<int> m_tiles; // row-major, m_width * m_height
	sf::Vector2i m_playerStart{1, 1};
	std::vector<Robot> m_robots;
	std::vector<Secret> m_secrets;
};
