#pragma once

#include <SFML/Graphics.hpp>

#include "bitmap_font.hpp"
#include "info_log.hpp"
#include "player_state.hpp"

// The original game's 320x200 screen furniture: the frame (gamescreen.png), and on top of it the
// weapon, item, keys and health panels plus the information box. Draw it with
// VirtualScreen::view(), i.e. in virtual 320x200 pixels.
class Hud {
public:
	// Loads the images from assets/images. False (with a message) if any is missing.
	bool load();

	// Call BEFORE drawing the world: the frame is opaque black over the game area.
	void drawFrame(sf::RenderTarget& target) const;

	// Call AFTER drawing the world.
	void drawPanels(sf::RenderTarget& target, const PlayerState& state, const InfoLog& info,
	                const BitmapFont& font) const;

private:
	sf::Texture m_frame;   // gamescreen.png  320x200
	sf::Texture m_faces;   // health.png      48x306, 6 faces of 48x51
	sf::Texture m_items;   // items.png       48x84,  4 items of 48x21
	sf::Texture m_keys;    // keys.png        16x42,  3 cards of 16x14
	sf::Texture m_weapons; // weapons.png     48x42,  2 weapons of 48x21
};
