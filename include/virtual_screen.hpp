#pragma once

#include <SFML/Graphics.hpp>

// A fixed-size pixel-art screen (the original game's 320x200) drawn scaled up
// by a whole number and centred in the window. Whole-number scaling keeps
// every pixel the same size, so nothing shimmers while the camera scrolls.
//
//   1280x800 window -> 4x      1920x1080 -> 5x (1600x1000, black bars)
class VirtualScreen {
public:
	explicit VirtualScreen(sf::Vector2u size) : m_size(size) {}

	// Call whenever the window size changes.
	void resize(sf::Vector2u windowSize);

	int scale() const { return m_scale; }

	// The whole virtual screen: draw the HUD frame and panels with this view.
	// One view unit = one virtual pixel.
	sf::View view() const;

	// A rectangle of the virtual screen (e.g. the game area) showing the world
	// around `center`. Anything outside the rectangle is clipped.
	sf::View areaView(const sf::IntRect& area, sf::Vector2f center) const;

private:
	sf::FloatRect viewport(const sf::IntRect& area) const;

	sf::Vector2u m_size;
	sf::Vector2u m_window{1, 1};
	int m_scale = 1;
	sf::Vector2i m_offset{0, 0};
};
