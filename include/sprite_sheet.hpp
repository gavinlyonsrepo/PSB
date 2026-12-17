#pragma once

#include <SFML/Graphics.hpp>
#include <string>

// Path of a sprite file, e.g. spritePath("player.png"). The sprite folder is set in ONE place:
// sprite_sheet.cpp.
std::string spritePath(const std::string& file);

// A sprite file like hover_bot.png: one column of square frames, frame 0 at the top.
class SpriteSheet {
public:
	// False (with a message) if the file can't be loaded.
	bool load(const std::string& path, int frameSize = 24);

	const sf::Texture& texture() const { return m_texture; }
	int frameCount() const { return m_frames; }
	sf::IntRect rect(int frame) const;

private:
	sf::Texture m_texture;
	int m_frameSize = 24;
	int m_frames = 0;
};
