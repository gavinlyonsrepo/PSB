#include "bitmap_font.hpp"

namespace {

// Position of a character in the font strip. The strip is in C64 screen-code order:
//   0 @   1-26 A-Z   27 [   29 ]   32-63 identical to ASCII 32-63
//   (space ! " # $ % & ' ( ) * + , - . / 0-9 : ; < = > ?)
// Lower case is drawn as upper case. Anything else becomes '?'.
int glyphIndex(char ch) {
	if (ch >= 'A' && ch <= 'Z') return ch - 'A' + 1;
	if (ch >= 'a' && ch <= 'z') return ch - 'a' + 1;
	if (ch >= 32 && ch <= 63) return ch;
	if (ch == '@') return 0;
	if (ch == '[') return 27;
	if (ch == ']') return 29;
	return 63; // '?'
}

} // namespace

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

	const float cellW = m_charSize.x * scale;
	const float cellH = m_charSize.y * scale;

	for (char ch : text) {
		if (ch == '\n') {
			cursor.x = position.x;
			cursor.y += cellH;
			continue;
		}

		// A space is just a gap: nothing to draw, whatever the font has at that position.
		if (ch == ' ') {
			cursor.x += cellW;
			continue;
		}

		const float tu = 0.f;
		const float tv = static_cast<float>(glyphIndex(ch) * static_cast<int>(m_charSize.y)); // vertical strip
		const float tw = static_cast<float>(m_charSize.x);
		const float th = static_cast<float>(m_charSize.y);

		const sf::Vector2f topLeft     = cursor;
		const sf::Vector2f topRight    = cursor + sf::Vector2f(cellW, 0.f);
		const sf::Vector2f bottomRight = cursor + sf::Vector2f(cellW, cellH);
		const sf::Vector2f bottomLeft  = cursor + sf::Vector2f(0.f, cellH);

		vertices.append(sf::Vertex(topLeft,     color, sf::Vector2f(tu,      tv)));
		vertices.append(sf::Vertex(topRight,    color, sf::Vector2f(tu + tw, tv)));
		vertices.append(sf::Vertex(bottomRight, color, sf::Vector2f(tu + tw, tv + th)));
		vertices.append(sf::Vertex(bottomLeft,  color, sf::Vector2f(tu,      tv + th)));

		cursor.x += cellW;
	}

	target.draw(vertices, states);
}
