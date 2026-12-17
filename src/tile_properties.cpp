#include "tile_properties.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

namespace {

struct FlagName {
	TileProperties::Flag flag;
	const char* name;
};

constexpr FlagName kNames[] = {
	{TileProperties::Solid,        "solid"},
	{TileProperties::Hazard,       "hazard"},
	{TileProperties::Searchable,   "searchable"},
	{TileProperties::Special,      "special"},
	{TileProperties::ShootThrough, "shootthrough"},
	{TileProperties::Transform,    "transform"},
};

} // namespace

std::uint8_t TileProperties::flags(int id) const {
	if (id < 0 || id >= tileCount()) return 0;
	return m_flags[static_cast<std::size_t>(id)];
}

void TileProperties::toggle(int id, Flag flag) {
	if (id < 0 || id >= tileCount()) return;
	m_flags[static_cast<std::size_t>(id)] ^= static_cast<std::uint8_t>(flag);
}

const char* TileProperties::name(Flag flag) {
	for (const FlagName& n : kNames)
		if (n.flag == flag) return n.name;
	return "?";
}

bool TileProperties::fromName(const std::string& text, Flag& out) {
	for (const FlagName& n : kNames) {
		if (text == n.name) {
			out = n.flag;
			return true;
		}
	}
	return false;
}

bool TileProperties::load(const std::string& path) {
	std::ifstream file(path);
	if (!file) return false;

	std::vector<std::uint8_t> parsed(m_flags.size(), 0);

	std::string line;
	int lineNo = 0;
	while (std::getline(file, line)) {
		++lineNo;
		std::istringstream iss(line);
		iss >> std::ws;
		if (iss.eof() || iss.peek() == '#') continue;

		int id;
		if (!(iss >> id)) {
			std::cerr << path << ":" << lineNo << ": expected a tile number\n";
			return false;
		}

		std::uint8_t flags = 0;
		std::string word;
		while (iss >> word) {
			if (word == "movable") { // old flag: objects are sprites now, there is nothing to mark
				std::cerr << path << ":" << lineNo << ": 'movable' is no longer used, ignored\n";
				continue;
			}
			Flag flag;
			if (!fromName(word, flag)) {
				std::cerr << path << ":" << lineNo << ": unknown flag '" << word << "'\n";
				return false;
			}
			flags |= static_cast<std::uint8_t>(flag);
		}

		if (id < 0 || id >= static_cast<int>(parsed.size())) {
			std::cerr << path << ":" << lineNo << ": tile " << id << " is not in the sheet, ignored\n";
			continue;
		}
		parsed[static_cast<std::size_t>(id)] = flags;
	}

	m_flags = std::move(parsed);
	return true;
}

bool TileProperties::save(const std::string& path) const {
	namespace fs = std::filesystem;

	// You spent hours marking tiles: always keep the previous version.
	std::error_code ec;
	if (fs::exists(path, ec))
		fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, ec);

	std::ofstream file(path);
	if (!file) {
		std::cerr << "Failed to save tile flags: " << path << "\n";
		return false;
	}

	file << "# Tile flags: <tile id> <flag> [<flag> ...]\n";
	file << "# flags: solid hazard searchable special shootthrough transform\n";

	for (int id = 0; id < tileCount(); ++id) {
		const std::uint8_t f = flags(id);
		if (f == 0) continue;

		file << id;
		for (const FlagName& n : kNames)
			if (f & n.flag) file << ' ' << n.name;
		file << '\n';
	}

	return static_cast<bool>(file);
}
