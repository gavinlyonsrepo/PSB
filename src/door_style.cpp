#include "door_style.hpp"

#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace {

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path;
	if (line > 0) std::cerr << ":" << line;
	std::cerr << ": " << message << "\n";
	return false;
}

bool shapeFromText(const std::string& text, DoorShape& out) {
	if (text == "h") out = DoorShape::Horizontal;
	else if (text == "v") out = DoorShape::Vertical;
	else if (text == "e") out = DoorShape::Elevator;
	else return false;
	return true;
}

const char* const kShapeNames[kDoorShapeCount] = {"horizontal", "vertical", "elevator"};

} // namespace

bool DoorStyle::load(const std::string& path, int tileCount) {
	std::ifstream file(path);
	if (!file) return false;

	std::map<int, Frame> frames[kDoorShapeCount]; // by frame number
	Swap swaps[kDoorShapeCount][4];
	sf::Time step = m_step;
	sf::Time hold = m_hold;
	sf::Time retry = m_retry;

	auto tileOk = [&](int tile) { return tile >= 0 && tile < tileCount; };

	std::string line;
	int lineNo = 0;
	while (std::getline(file, line)) {
		++lineNo;

		const std::size_t hash = line.find('#');
		if (hash != std::string::npos) line.erase(hash);

		std::istringstream iss(line);
		std::string word;
		if (!(iss >> word)) continue; // blank

		if (word == "frame") {
			std::string direction;
			DoorShape shape = DoorShape::Horizontal;
			int n;
			Frame tiles;
			if (!(iss >> direction >> n >> tiles[0] >> tiles[1] >> tiles[2]) || !shapeFromText(direction, shape))
				return fail(path, lineNo, "expected 'frame <h|v|e> <n> <tile> <tile> <tile>'");

			std::string extra;
			if (iss >> extra) return fail(path, lineNo, "too many numbers");
			if (n < 0) return fail(path, lineNo, "frame numbers start at 0");
			for (const int tile : tiles)
				if (!tileOk(tile)) return fail(path, lineNo, "tile " + std::to_string(tile) + " is not in the tileset");

			auto& set = frames[static_cast<int>(shape)];
			if (set.count(n)) return fail(path, lineNo, "frame " + std::to_string(n) + " is defined twice");
			set[n] = tiles;

		} else if (word == "lock") {
			std::string direction, color;
			DoorShape shape = DoorShape::Horizontal;
			DoorLock lock = DoorLock::None;
			Swap swap;
			if (!(iss >> direction >> color >> swap.from >> swap.to) || !shapeFromText(direction, shape) ||
			    shape == DoorShape::Elevator || !fromString(color, lock) || lock == DoorLock::None)
				return fail(path, lineNo, "expected 'lock <h|v> <red|green|blue> <tile> <replacement tile>'");

			if (!tileOk(swap.from) || !tileOk(swap.to))
				return fail(path, lineNo, "tile is not in the tileset");
			swaps[static_cast<int>(shape)][static_cast<int>(lock)] = swap;

		} else if (word == "step_ms" || word == "hold_ms" || word == "retry_ms") {
			int ms;
			if (!(iss >> ms) || ms <= 0) return fail(path, lineNo, "expected '" + word + " <milliseconds above 0>'");
			if (word == "step_ms") step = sf::milliseconds(ms);
			else if (word == "hold_ms") hold = sf::milliseconds(ms);
			else retry = sf::milliseconds(ms);

		} else {
			return fail(path, lineNo, "unknown word '" + word + "'");
		}
	}

	// horizontal and vertical doors are required, elevator doors are optional
	if (frames[0].size() < 2 || frames[1].size() < 2)
		return fail(path, 0, "horizontal and vertical doors both need at least 2 frames (closed and open)");
	if (!frames[2].empty() && frames[2].size() < 2)
		return fail(path, 0, "elevator doors need at least 2 frames (closed and open)");

	// frame numbers must be 0, 1, 2 ... without gaps
	std::vector<Frame> ordered[kDoorShapeCount];
	for (int s = 0; s < kDoorShapeCount; ++s) {
		int expected = 0;
		for (const auto& entry : frames[s]) {
			if (entry.first != expected++)
				return fail(path, 0, std::string(kShapeNames[s]) + " frames must be numbered 0, 1, 2 ... without gaps");
			ordered[s].push_back(entry.second);
		}
	}

	for (int s = 0; s < kDoorShapeCount; ++s) {
		m_frames[s] = std::move(ordered[s]);
		for (int l = 0; l < 4; ++l) m_swaps[s][l] = swaps[s][l];
	}
	m_step = step;
	m_hold = hold;
	m_retry = retry;
	return true;
}

DoorStyle::Frame DoorStyle::frame(DoorShape shape, DoorLock lock, int n) const {
	Frame tiles = m_frames[static_cast<int>(shape)][static_cast<std::size_t>(n)];

	const Swap& swap = m_swaps[static_cast<int>(shape)][static_cast<int>(lock)];
	if (swap.from >= 0)
		for (int& tile : tiles)
			if (tile == swap.from) tile = swap.to;

	return tiles;
}
