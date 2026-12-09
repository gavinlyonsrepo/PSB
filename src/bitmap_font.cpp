#include "bitmap_font.hpp"
#include <cstdint>

bool BitmapFont::load(const std::string& texturePath) {
	if (!m_texture.loadFromFile(texturePath))
		return false;

	m_texture.setSmooth(false);
	return true;
}

void BitmapFont::draw(sf::RenderTarget& target, const std::string& text,
	sf::Vector2f position,
	sf::Color color,
	float scale) const {

	sf::RenderStates states;
	states.texture = &m_texture;

	sf::VertexArray vertices(sf::Quads);
	sf::Vector2f cursor = position;

	for (char ch : text) {
		if (ch == '\n') {
			cursor.x = position.x;
			cursor.y += m_charSize.y * scale;
			continue;
		}

		std::uint8_t index = 63; // fallback character (e.g. '?')
        if (ch >= 'A' && ch <= 'Z') {
            index = ch - 'A' + 1; // 'A' is at index 1
        } else if (ch >= '0' && ch <= '9') {
            index = ch - '0' + 48; // digits start at index 48
        } else if (ch >= 'a' && ch <= 'z') {
            index = ch - 'a' + 1; // treat lowercase as uppercase
        } else if (ch == ' ') {
            index = 38; // space
        } else if (ch == '.') {
            index = 46;
        } else if (ch == ':') {
            index = 58;
        } // add more symbols as needed
		int ty = index * m_charSize.y; // vertical strip

		sf::FloatRect texRect(0, ty, m_charSize.x, m_charSize.y);

		sf::Vector2f topLeft     = cursor;
		sf::Vector2f topRight    = cursor + sf::Vector2f(m_charSize.x * scale, 0);
		sf::Vector2f bottomRight = cursor + sf::Vector2f(m_charSize.x * scale, m_charSize.y * scale);
		sf::Vector2f bottomLeft  = cursor + sf::Vector2f(0, m_charSize.y * scale);

		vertices.append({topLeft, color, sf::Vector2f(texRect.left, texRect.top)});
		vertices.append({topRight, color, sf::Vector2f(texRect.left + texRect.width, texRect.top)});
		vertices.append({bottomRight, color, sf::Vector2f(texRect.left + texRect.width, texRect.top + texRect.height)});
		vertices.append({bottomLeft, color, sf::Vector2f(texRect.left, texRect.top + texRect.height)});

		cursor.x += m_charSize.x * scale;
	}

	target.draw(vertices, states);
}
