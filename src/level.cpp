#include "level.hpp"

#include <cassert>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

#include "tile_properties.hpp"

namespace {

struct Directive {
	std::string word;
	int x = 0;
	int y = 0;
	int type = 0;
	int line = 0;
};

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path;
	if (line > 0) std::cerr << ":" << line;
	std::cerr << ": " << message << "\n";
	return false;
}

} // namespace

Level Level::blank(int width, int height, int fillTile) {
	Level level;
	level.m_width = width;
	level.m_height = height;
	level.m_tiles.assign(static_cast<std::size_t>(width) * height, fillTile);
	level.m_playerStart = {1, 1};
	return level;
}

bool Level::load(const std::string& path, int tileCount) {
	std::ifstream file(path);
	if (!file) return fail(path, 0, "cannot open level file");

	Level parsed;
	std::vector<Directive> directives;

	std::string line;
	int lineNo = 0;

	while (std::getline(file, line)) {
		++lineNo;
		std::istringstream iss(line);
		iss >> std::ws;
		if (iss.eof() || iss.peek() == '#') continue; // blank or comment

		if (std::isalpha(static_cast<unsigned char>(iss.peek()))) {
			// directive: <word> <x> <y> [type]
			Directive d;
			d.line = lineNo;
			iss >> d.word;
			if (!(iss >> d.x >> d.y))
				return fail(path, lineNo, "expected '" + d.word + " <x> <y> [type]'");

			if (!(iss >> d.type)) d.type = 0;
			else iss >> std::ws;
			if (!iss.eof()) return fail(path, lineNo, "unexpected text after directive");

			directives.push_back(d);
			continue;
		}

		// tile row
		std::vector<int> row;
		int id;
		while (iss >> id) {
			if (id < 0 || id >= tileCount)
				return fail(path, lineNo, "tile id " + std::to_string(id) + " is outside 0.." +
				                          std::to_string(tileCount - 1));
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

	bool havePlayer = false;
	for (const Directive& d : directives) {
		if (!parsed.inBounds(d.x, d.y))
			return fail(path, d.line, d.word + " at " + std::to_string(d.x) + "," +
			                          std::to_string(d.y) + " is outside the level");

		if (d.word == "player") {
			if (havePlayer) return fail(path, d.line, "a level can only have one player");
			parsed.m_playerStart = {d.x, d.y};
			havePlayer = true;
		} else if (d.word == "robot") {
			parsed.m_placements.push_back({PlacementKind::Robot, {d.x, d.y}, d.type});
		} else if (d.word == "secret") {
			parsed.m_placements.push_back({PlacementKind::Secret, {d.x, d.y}, d.type});
		} else {
			return fail(path, d.line, "unknown directive '" + d.word + "'");
		}
	}

	if (!havePlayer) {
		std::cerr << path << ": no 'player' line, defaulting to 1 1\n";
		parsed.m_playerStart = parsed.inBounds(1, 1) ? sf::Vector2i(1, 1) : sf::Vector2i(0, 0);
	}
	if (parsed.isSolid(parsed.m_playerStart.x, parsed.m_playerStart.y))
		std::cerr << path << ": warning: player starts on a solid tile\n";

	*this = std::move(parsed);
	return true;
}

bool Level::save(const std::string& path) const {
	std::ofstream file(path);
	if (!file) {
		std::cerr << "Failed to save level: " << path << "\n";
		return false;
	}

	for (int y = 0; y < m_height; ++y) {
		for (int x = 0; x < m_width; ++x) {
			if (x > 0) file << ' ';
			file << tile(x, y);
		}
		file << '\n';
	}

	file << "player " << m_playerStart.x << ' ' << m_playerStart.y << '\n';
	for (const Placement& p : m_placements) {
		file << (p.kind == PlacementKind::Robot ? "robot " : "secret ")
		     << p.pos.x << ' ' << p.pos.y << ' ' << p.type << '\n';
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

bool Level::isSolid(int x, int y) const {
	return !inBounds(x, y) || tile_props::isSolid(tile(x, y));
}

std::vector<Level::Placement> Level::placementsAt(int x, int y) const {
	std::vector<Placement> result;
	for (const Placement& p : m_placements)
		if (p.pos.x == x && p.pos.y == y)
			result.push_back(p);
	return result;
}
