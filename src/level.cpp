#include "level.hpp"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

#include "tile_properties.hpp"

namespace {

struct Directive {
	std::vector<std::string> tok;
	int line = 0;
};

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path;
	if (line > 0) std::cerr << ":" << line;
	std::cerr << ": " << message << "\n";
	return false;
}

bool parseInt(const std::string& text, int& out) {
	if (text.empty()) return false;
	char* end = nullptr;
	const long value = std::strtol(text.c_str(), &end, 10);
	if (*end != '\0') return false;
	out = static_cast<int>(value);
	return true;
}

// Matches "name <text>" and returns the trimmed text (may be empty).
bool parseNameLine(const std::string& line, std::string& out) {
	std::size_t i = line.find_first_not_of(" \t");
	if (i == std::string::npos) return false;

	static const std::string key = "name";
	if (line.compare(i, key.size(), key) != 0) return false;
	i += key.size();

	// must be followed by whitespace or end of line (so "names" doesn't match)
	if (i < line.size() && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') return false;

	const std::size_t b = line.find_first_not_of(" \t", i);
	const std::size_t e = line.find_last_not_of(" \t\r");
	if (b == std::string::npos || e == std::string::npos || e < b)
		out.clear();
	else
		out = line.substr(b, e - b + 1);
	return true;
}

} // namespace

// ---------------------------------------------------------------- enums

const char* toString(RobotType type) {
	switch (type) {
		case RobotType::Hover:  return "hover";
		case RobotType::Roller: return "roller";
		case RobotType::Evil:   return "evil";
	}
	return "?";
}

const char* toString(Patrol patrol) {
	return patrol == Patrol::NorthSouth ? "ns" : "we";
}

const char* toString(SecretType type) {
	switch (type) {
		case SecretType::Emp:    return "emp";
		case SecretType::Magnet: return "magnet";
		case SecretType::Medkit: return "medkit";
		case SecretType::Bomb:   return "bomb";
		case SecretType::Ammo:   return "ammo";
		case SecretType::RedKey:   return "redkey";
		case SecretType::GreenKey: return "greenkey";
		case SecretType::BlueKey:  return "bluekey";
	}
	return "?";
}

bool fromString(const std::string& text, RobotType& out) {
	if (text == "hover") out = RobotType::Hover;
	else if (text == "roller") out = RobotType::Roller;
	else if (text == "evil") out = RobotType::Evil;
	else return false;
	return true;
}

bool fromString(const std::string& text, Patrol& out) {
	if (text == "ns") out = Patrol::NorthSouth;
	else if (text == "we") out = Patrol::WestEast;
	else return false;
	return true;
}

bool fromString(const std::string& text, SecretType& out) {
	if (text == "emp") out = SecretType::Emp;
	else if (text == "magnet") out = SecretType::Magnet;
	else if (text == "medkit") out = SecretType::Medkit;
	else if (text == "bomb") out = SecretType::Bomb;
	else if (text == "ammo") out = SecretType::Ammo;
	else if (text == "redkey") out = SecretType::RedKey;
	else if (text == "greenkey") out = SecretType::GreenKey;
	else if (text == "bluekey") out = SecretType::BlueKey;
	else return false;
	return true;
}

const char* toString(DoorLock lock) {
	switch (lock) {
		case DoorLock::None:  return "none";
		case DoorLock::Red:   return "red";
		case DoorLock::Green: return "green";
		case DoorLock::Blue:  return "blue";
	}
	return "?";
}

bool fromString(const std::string& text, DoorLock& out) {
	if (text == "none") out = DoorLock::None;
	else if (text == "red") out = DoorLock::Red;
	else if (text == "green") out = DoorLock::Green;
	else if (text == "blue") out = DoorLock::Blue;
	else return false;
	return true;
}

// ---------------------------------------------------------------- Level

Level Level::blank(int width, int height, int fillTile) {
	Level level;
	level.m_width = width;
	level.m_height = height;
	level.m_tiles.assign(static_cast<std::size_t>(width) * height, fillTile);
	level.m_playerStart = {1, 1};
	return level;
}

std::string Level::readName(const std::string& path, const std::string& fallback) {
	std::ifstream file(path);
	std::string line;
	std::string name;
	while (std::getline(file, line))
		if (parseNameLine(line, name) && !name.empty())
			return name;
	return fallback;
}

bool Level::load(const std::string& path) {
	std::ifstream file(path);
	if (!file) return fail(path, 0, "cannot open level file");

	Level parsed;
	std::vector<Directive> directives;

	std::string line;
	int lineNo = 0;

	while (std::getline(file, line)) {
		++lineNo;

		std::string nameText;
		if (parseNameLine(line, nameText)) {
			parsed.m_name = nameText;
			continue;
		}

		std::istringstream iss(line);
		iss >> std::ws;
		if (iss.eof() || iss.peek() == '#') continue; // blank or comment

		if (std::isalpha(static_cast<unsigned char>(iss.peek()))) {
			Directive d;
			d.line = lineNo;
			std::string token;
			while (iss >> token) d.tok.push_back(token);
			directives.push_back(std::move(d));
			continue;
		}

		// tile row
		std::vector<int> row;
		int id;
		while (iss >> id) {
			if (id < 0) return fail(path, lineNo, "negative tile id");
			row.push_back(id);
		}
		if (!iss.eof()) return fail(path, lineNo, "unexpected text in tile row");

		if (parsed.m_height == 0) {
			parsed.m_width = static_cast<int>(row.size());
		} else if (static_cast<int>(row.size()) != parsed.m_width) {
			return fail(path, lineNo, "row has " + std::to_string(row.size()) +
			                          " tiles, expected " + std::to_string(parsed.m_width));
		}
		parsed.m_tiles.insert(parsed.m_tiles.end(), row.begin(), row.end());
		++parsed.m_height;
	}

	if (parsed.m_height == 0) return fail(path, 0, "level has no tile rows");

	// Reads "<x> <y>" tokens and checks they are inside the grid.
	auto position = [&](const Directive& d, const std::string& sx, const std::string& sy,
	                    sf::Vector2i& pos) -> bool {
		if (!parseInt(sx, pos.x) || !parseInt(sy, pos.y))
			return fail(path, d.line, "coordinates must be numbers");
		if (!parsed.inBounds(pos.x, pos.y))
			return fail(path, d.line, "position " + std::to_string(pos.x) + "," +
			                          std::to_string(pos.y) + " is outside the level");
		return true;
	};

	bool havePlayer = false;
	for (const Directive& d : directives) {
		const std::string& word = d.tok[0];
		const std::size_t n = d.tok.size();
		sf::Vector2i pos;

		if (word == "tileset") {
			if (n != 2) return fail(path, d.line, "expected 'tileset <file>'");
			parsed.m_tilesetFile = d.tok[1];

		} else if (word == "player") {
			if (n != 3) return fail(path, d.line, "expected 'player <x> <y>'");
			if (havePlayer) return fail(path, d.line, "a level can only have one player");
			if (!position(d, d.tok[1], d.tok[2], pos)) return false;
			parsed.m_playerStart = pos;
			havePlayer = true;

		} else if (word == "robot") {
			if (n != 4 && n != 5) return fail(path, d.line, "expected 'robot <type> <x> <y> [ns|we]'");
			Robot robot;
			if (!fromString(d.tok[1], robot.type))
				return fail(path, d.line, "unknown robot type '" + d.tok[1] + "'");
			if (!position(d, d.tok[2], d.tok[3], pos)) return false;
			robot.pos = pos;
			if (n == 5 && !fromString(d.tok[4], robot.patrol))
				return fail(path, d.line, "patrol must be ns or we");
			if (parsed.robotAt(pos.x, pos.y))
				return fail(path, d.line, "two robots on one square");
			parsed.m_robots.push_back(robot);

		} else if (word == "secret") {
			if (n != 4) return fail(path, d.line, "expected 'secret <type> <x> <y>'");
			Secret secret;
			if (!fromString(d.tok[1], secret.type))
				return fail(path, d.line, "unknown secret type '" + d.tok[1] + "'");
			if (!position(d, d.tok[2], d.tok[3], pos)) return false;
			secret.pos = pos;
			if (parsed.secretAt(pos.x, pos.y))
				return fail(path, d.line, "two secrets on one square");
			parsed.m_secrets.push_back(secret);

		} else if (word == "object") {
			if (n != 4 && n != 5) return fail(path, d.line, "expected 'object <picture> <x> <y> [hidden item]'");
			Object object;
			if (!parseInt(d.tok[1], object.type) || object.type < 0)
				return fail(path, d.line, "the picture number must be 0 or more");
			if (!position(d, d.tok[2], d.tok[3], pos)) return false;
			object.pos = pos;
			if (n == 5) {
				SecretType content;
				if (!fromString(d.tok[4], content)) return fail(path, d.line, "unknown hidden item '" + d.tok[4] + "'");
				object.content = content;
			}
			if (parsed.objectAt(pos.x, pos.y)) return fail(path, d.line, "two objects on one square");
			parsed.m_objects.push_back(object);

		} else if (word == "door") {
			if (n != 4 && n != 5) return fail(path, d.line, "expected 'door <h|v|e> <x> <y> [red|green|blue]'");
			Door door;
			if (d.tok[1] == "h") door.shape = DoorShape::Horizontal;
			else if (d.tok[1] == "v") door.shape = DoorShape::Vertical;
			else if (d.tok[1] == "e") door.shape = DoorShape::Elevator;
			else return fail(path, d.line, "a door is h (horizontal), v (vertical) or e (elevator)");
			if (!position(d, d.tok[2], d.tok[3], pos)) return false;
			door.pos = pos;
			if (n == 5) {
				if (door.shape == DoorShape::Elevator) return fail(path, d.line, "an elevator door has no key card");
				if (!fromString(d.tok[4], door.lock)) return fail(path, d.line, "a door's key card is red, green or blue");
			}
			if (!parsed.canHoldDoor(door))
				return fail(path, d.line, "the door does not fit inside the level (it is three tiles long)");
			for (const Door& other : parsed.m_doors)
				for (const sf::Vector2i& a : doorCells(door))
					for (const sf::Vector2i& b : doorCells(other))
						if (a == b) return fail(path, d.line, "two doors overlap");
			parsed.m_doors.push_back(door);

		} else {
			return fail(path, d.line, "unknown directive '" + word + "'");
		}
	}

	if (!havePlayer) {
		std::cerr << path << ": no 'player' line, defaulting to 1 1\n";
		parsed.m_playerStart = parsed.inBounds(1, 1) ? sf::Vector2i(1, 1) : sf::Vector2i(0, 0);
	}

	*this = std::move(parsed);
	return true;
}

bool Level::save(const std::string& path) const {
	namespace fs = std::filesystem;

	// Keep the previous version, a bad edit should never destroy a level.
	std::error_code ec;
	if (fs::exists(path, ec))
		fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec);

	std::ofstream file(path);
	if (!file) {
		std::cerr << "Failed to save level: " << path << "\n";
		return false;
	}

	file << "tileset " << m_tilesetFile << '\n';
	if (!m_name.empty()) file << "name " << m_name << '\n';

	for (int y = 0; y < m_height; ++y) {
		for (int x = 0; x < m_width; ++x) {
			if (x > 0) file << ' ';
			file << tile(x, y);
		}
		file << '\n';
	}

	file << "player " << m_playerStart.x << ' ' << m_playerStart.y << '\n';
	for (const Robot& r : m_robots)
		file << "robot " << toString(r.type) << ' ' << r.pos.x << ' ' << r.pos.y << ' ' << toString(r.patrol) << '\n';
	for (const Secret& s : m_secrets)
		file << "secret " << toString(s.type) << ' ' << s.pos.x << ' ' << s.pos.y << '\n';
	for (const Door& d : m_doors) {
		file << "door " << (d.shape == DoorShape::Elevator ? 'e' : d.shape == DoorShape::Vertical ? 'v' : 'h') << ' ' << d.pos.x << ' ' << d.pos.y;
		if (d.lock != DoorLock::None) file << ' ' << toString(d.lock);
		file << '\n';
	}

	for (const Object& o : m_objects) {
		file << "object " << o.type << ' ' << o.pos.x << ' ' << o.pos.y;
		if (o.content) file << ' ' << toString(*o.content);
		file << '\n';
	}

	return static_cast<bool>(file);
}

int Level::tile(int x, int y) const {
	assert(inBounds(x, y));
	return m_tiles[static_cast<std::size_t>(y) * m_width + x];
}

void Level::setTile(int x, int y, int id) {
	assert(inBounds(x, y));
	m_tiles[static_cast<std::size_t>(y) * m_width + x] = id;
}

int Level::maxTileId() const {
	if (m_tiles.empty()) return -1;
	return *std::max_element(m_tiles.begin(), m_tiles.end());
}

bool Level::isSolid(int x, int y, const TileProperties& props) const {
	return !inBounds(x, y) || props.has(tile(x, y), TileProperties::Solid);
}

const Robot* Level::robotAt(int x, int y) const {
	for (const Robot& r : m_robots)
		if (r.pos.x == x && r.pos.y == y) return &r;
	return nullptr;
}

void Level::setRobot(const Robot& robot) {
	for (Robot& r : m_robots) {
		if (r.pos == robot.pos) {
			r = robot;
			return;
		}
	}
	m_robots.push_back(robot);
}

bool Level::removeRobotAt(int x, int y) {
	const auto it = std::remove_if(m_robots.begin(), m_robots.end(),
		[&](const Robot& r) { return r.pos.x == x && r.pos.y == y; });
	const bool removed = (it != m_robots.end());
	m_robots.erase(it, m_robots.end());
	return removed;
}

const Secret* Level::secretAt(int x, int y) const {
	for (const Secret& s : m_secrets)
		if (s.pos.x == x && s.pos.y == y) return &s;
	return nullptr;
}

void Level::setSecret(const Secret& secret) {
	for (Secret& s : m_secrets) {
		if (s.pos == secret.pos) {
			s = secret;
			return;
		}
	}
	m_secrets.push_back(secret);
}

bool Level::removeSecretAt(int x, int y) {
	const auto it = std::remove_if(m_secrets.begin(), m_secrets.end(),
		[&](const Secret& s) { return s.pos.x == x && s.pos.y == y; });
	const bool removed = (it != m_secrets.end());
	m_secrets.erase(it, m_secrets.end());
	return removed;
}

const Door* Level::doorAt(int x, int y) const {
	for (const Door& d : m_doors)
		if (d.pos.x == x && d.pos.y == y) return &d;
	return nullptr;
}

bool Level::canHoldDoor(const Door& door) const {
	for (const sf::Vector2i& cell : doorCells(door))
		if (!inBounds(cell.x, cell.y)) return false;
	return true;
}

void Level::setDoor(const Door& door) {
	for (Door& d : m_doors) {
		if (d.pos == door.pos) {
			d = door;
			return;
		}
	}
	m_doors.push_back(door);
}

bool Level::removeDoorAt(int x, int y) {
	const auto it = std::remove_if(m_doors.begin(), m_doors.end(),
		[&](const Door& d) { return d.pos.x == x && d.pos.y == y; });
	const bool removed = (it != m_doors.end());
	m_doors.erase(it, m_doors.end());
	return removed;
}

const Object* Level::objectAt(int x, int y) const {
	for (const Object& o : m_objects)
		if (o.pos.x == x && o.pos.y == y) return &o;
	return nullptr;
}

void Level::setObject(const Object& object) {
	for (Object& o : m_objects) {
		if (o.pos == object.pos) {
			o = object;
			return;
		}
	}
	m_objects.push_back(object);
}

bool Level::removeObjectAt(int x, int y) {
	const auto it = std::remove_if(m_objects.begin(), m_objects.end(),
		[&](const Object& o) { return o.pos.x == x && o.pos.y == y; });
	const bool removed = (it != m_objects.end());
	m_objects.erase(it, m_objects.end());
	return removed;
}

bool Level::setObjectContent(int x, int y, std::optional<SecretType> content) {
	for (Object& o : m_objects) {
		if (o.pos.x == x && o.pos.y == y) {
			o.content = content;
			return true;
		}
	}
	return false;
}
