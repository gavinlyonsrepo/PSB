#ifndef BITMAP_FONT_HPP
#define BITMAP_FONT_HPP

#include <SFML/Graphics.hpp>
#include <string>

class BitmapFont {
public:
	bool load(const std::string& texturePath);
	void draw(sf::RenderTarget& target, const std::string& text,
		sf::Vector2f position,
		sf::Color color = sf::Color::White,
		float scale = 1.0f) const;

private:
	sf::Texture m_texture;
	sf::VertexArray m_vertices;
	sf::Vector2u m_charSize = {8, 8}; // width x height
};

#endif // BITMAP_FONT_HPP
