#include "hud.hpp"

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>

#include "app.hpp"

// All positions are in virtual 320x200 pixels, measured from the original game.
namespace {

constexpr float kPanelX = 272.f; // left edge of the icons in the right panel (panel is 48 wide)

const sf::Color kInfoColor(162, 227, 0);
const sf::Color kDigitColor(243, 243, 243);

// 12 health segments, red (left) to green (right)
const sf::Color kBarColors[PlayerState::kMaxHealth] = {
	sf::Color(227, 0, 0),    sf::Color(227, 32, 0),  sf::Color(227, 32, 0),  sf::Color(227, 97, 0),
	sf::Color(195, 130, 0),  sf::Color(195, 227, 0), sf::Color(162, 227, 0), sf::Color(162, 227, 0),
	sf::Color(97, 227, 0),   sf::Color(65, 227, 0),  sf::Color(32, 227, 0),  sf::Color(0, 227, 0),
};

// 6 triangles under the bar, one per two segments
const sf::Color kTriangleColors[6] = {
	sf::Color(227, 0, 0),   sf::Color(227, 32, 0), sf::Color(195, 130, 0),
	sf::Color(162, 227, 0), sf::Color(97, 227, 0), sf::Color(32, 227, 0),
};

bool loadTexture(sf::Texture& texture, const char* file) {
	const std::string path = assetPath(std::string("images/") + file);
	if (!texture.loadFromFile(path)) {
		std::cerr << "Failed to load " << path << "\n";
		return false;
	}
	texture.setSmooth(false);
	return true;
}

void drawIcon(sf::RenderTarget& target, const sf::Texture& texture, const sf::IntRect& rect, sf::Vector2f pos) {
	sf::Sprite sprite(texture, rect);
	sprite.setPosition(pos);
	target.draw(sprite);
}

void addRect(sf::VertexArray& va, float x, float y, float w, float h, sf::Color color) {
	va.append(sf::Vertex(sf::Vector2f(x, y), color));
	va.append(sf::Vertex(sf::Vector2f(x + w, y), color));
	va.append(sf::Vertex(sf::Vector2f(x + w, y + h), color));
	va.append(sf::Vertex(sf::Vector2f(x, y + h), color));
}

// "007", "100"... counts are always three digits
std::string threeDigits(int value) {
	char buf[16];
	std::snprintf(buf, sizeof buf, "%03d", std::clamp(value, 0, 999));
	return buf;
}

} // namespace

bool Hud::load() {
	bool ok = true;
	ok = loadTexture(m_frame, "gamescreen.png") && ok;
	ok = loadTexture(m_faces, "health.png") && ok;
	ok = loadTexture(m_items, "items.png") && ok;
	ok = loadTexture(m_keys, "keys.png") && ok;
	ok = loadTexture(m_weapons, "weapons.png") && ok;
	return ok;
}

void Hud::drawFrame(sf::RenderTarget& target) const {
	sf::Sprite frame(m_frame);
	target.draw(frame);
}

void Hud::drawPanels(sf::RenderTarget& target, const PlayerState& state, const InfoLog& info,
                     const BitmapFont& font) const {
	// Weapon: picture, ammo below
	if (state.hasWeapon[state.weapon]) {
		drawIcon(target, m_weapons, sf::IntRect(0, state.weapon * 21, 48, 21), sf::Vector2f(kPanelX, 12.f));
		font.draw(target, threeDigits(state.ammo[state.weapon]), sf::Vector2f(296.f, 31.f), kDigitColor);
	}

	// Item: picture, count below (nothing shown while the selected item has none)
	if (state.items[state.item] > 0) {
		drawIcon(target, m_items, sf::IntRect(0, state.item * 21, 48, 21), sf::Vector2f(kPanelX, 54.f));
		font.draw(target, threeDigits(state.items[state.item]), sf::Vector2f(296.f, 79.f), kDigitColor);
	}

	// Key cards: three slots side by side, only the ones the player has
	for (int i = 0; i < kKeyCount; ++i) {
		if (!state.keys[i]) continue;
		drawIcon(target, m_keys, sf::IntRect(0, i * 14, 16, 14),
		         sf::Vector2f(kPanelX + 16.f * static_cast<float>(i), 106.f));
	}

	// Health: face, then 12 segments (filled from the left) and the 6 triangles
	drawIcon(target, m_faces, sf::IntRect(0, state.faceFrame() * 51, 48, 51), sf::Vector2f(kPanelX, 131.f));

	sf::VertexArray bar(sf::Quads);
	for (int i = 0; i < state.health; ++i)
		addRect(bar, kPanelX + 4.f * static_cast<float>(i), 184.f, 3.f, 8.f, kBarColors[i]);

	for (int j = 0; j < 6; ++j) {
		const float centre = kPanelX + 8.f * static_cast<float>(j) + 3.f;
		for (int row = 0; row < 4; ++row) // widths 1, 3, 5, 7
			addRect(bar, centre - static_cast<float>(row), 193.f + static_cast<float>(row),
			        static_cast<float>(2 * row + 1), 1.f, kTriangleColors[j]);
	}
	target.draw(bar);

	// Information box: three lines of 8 px text
	for (int i = 0; i < InfoLog::kLines; ++i)
		font.draw(target, info.line(i), sf::Vector2f(0.f, 176.f + 8.f * static_cast<float>(i)), kInfoColor);
}
