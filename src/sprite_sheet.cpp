#include "sprite_sheet.hpp"

#include <algorithm>
#include <iostream>

#include "app.hpp"

std::string spritePath(const std::string& file) {
	return assetPath("sprites/" + file); // the one place that knows where the sprite files are
}

bool SpriteSheet::load(const std::string& path, int frameSize) {
	if (!m_texture.loadFromFile(path)) {
		std::cerr << "Failed to load sprites: " << path << "\n";
		return false;
	}
	m_texture.setSmooth(false);

	m_frameSize = frameSize;
	m_frames = static_cast<int>(m_texture.getSize().y) / frameSize;
	if (m_frames == 0 || static_cast<int>(m_texture.getSize().x) < frameSize) {
		std::cerr << path << " is smaller than one " << frameSize << "x" << frameSize << " frame\n";
		m_frames = 0;
		return false;
	}
	return true;
}

sf::IntRect SpriteSheet::rect(int frame) const {
	frame = std::clamp(frame, 0, std::max(0, m_frames - 1));
	return sf::IntRect(0, frame * m_frameSize, m_frameSize, m_frameSize);
}
