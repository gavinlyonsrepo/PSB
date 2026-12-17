#include "tile_animations.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

namespace {

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path << ":" << line << ": " << message << "\n";
	return false;
}

} // namespace

bool TileAnimations::load(const std::string& path, const std::string& imageDir,
                          sf::Vector2u tileSize, int tileCount) {
	std::ifstream file(path);
	if (!file) return false;

	std::string imageFile;
	std::vector<TileAnimation> parsed;
	std::vector<int> lines; // line number of each parsed animation, for error messages

	std::string line;
	int lineNo = 0;
	while (std::getline(file, line)) {
		++lineNo;

		const std::size_t hash = line.find('#');
		if (hash != std::string::npos) line.erase(hash);

		std::istringstream iss(line);
		std::string word;
		if (!(iss >> word)) continue; // blank

		if (word == "image") {
			if (!(iss >> imageFile)) return fail(path, lineNo, "expected 'image <file>'");

		} else if (word == "anim") {
			TileAnimation a;
			if (!(iss >> a.tile >> a.frameMs))
				return fail(path, lineNo, "expected 'anim <tile> <ms per frame> <frame> <frame> ...'");

			int frame;
			while (iss >> frame) a.frames.push_back(frame);
			if (!iss.eof()) return fail(path, lineNo, "frames must be numbers");

			if (a.frames.empty()) return fail(path, lineNo, "an animation needs at least one frame");
			if (a.frameMs <= 0) return fail(path, lineNo, "milliseconds per frame must be above 0");
			if (a.tile < 0 || a.tile >= tileCount)
				return fail(path, lineNo, "tile " + std::to_string(a.tile) + " is not in the tileset");

			parsed.push_back(std::move(a));
			lines.push_back(lineNo);

		} else {
			return fail(path, lineNo, "unknown word '" + word + "'");
		}
	}

	if (imageFile.empty()) return fail(path, 0, "no 'image <file>' line");

	sf::Texture image;
	const std::string imagePath = imageDir + imageFile;
	if (!image.loadFromFile(imagePath)) return fail(path, 0, "cannot load " + imagePath);
	image.setSmooth(false);

	if (image.getSize().x < tileSize.x)
		return fail(path, 0, imageFile + " is narrower than a tile");
	const int frameCount = static_cast<int>(image.getSize().y / tileSize.y);

	std::unordered_map<int, TileAnimation> byTile;
	for (std::size_t i = 0; i < parsed.size(); ++i) {
		for (const int frame : parsed[i].frames) {
			if (frame < 0 || frame >= frameCount)
				return fail(path, lines[i], "frame " + std::to_string(frame) + " is outside " + imageFile +
				                            " (it has " + std::to_string(frameCount) + " tiles, numbered from 0)");
		}
		if (byTile.count(parsed[i].tile))
			return fail(path, lines[i], "tile " + std::to_string(parsed[i].tile) + " already has an animation");

		const int tile = parsed[i].tile;
		byTile.emplace(tile, std::move(parsed[i]));
	}

	// everything checked: take it over
	m_texture.swap(image);
	m_tileSize = tileSize;
	m_frameCount = frameCount;
	m_byTile = std::move(byTile);
	return true;
}

const TileAnimation* TileAnimations::find(int tile) const {
	const auto it = m_byTile.find(tile);
	return it == m_byTile.end() ? nullptr : &it->second;
}

sf::IntRect TileAnimations::frameRect(int frame) const {
	return sf::IntRect(0, frame * static_cast<int>(m_tileSize.y),
	                   static_cast<int>(m_tileSize.x), static_cast<int>(m_tileSize.y));
}
