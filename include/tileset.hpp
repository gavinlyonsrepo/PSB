#pragma once

#include <SFML/Graphics.hpp>
#include <string>

// A tileset image laid out as a grid of cells. E
class Tileset {
public:
	bool load(const std::string& path,
	          sf::Vector2u tileSize = {24, 24});

	const sf::Texture& texture() const { return m_texture; }
	sf::Vector2u tileSize() const { return m_tileSize; }
	int tileCount() const { return m_columns * m_rows; }
	bool isValidId(int id) const { return id >= 0 && id < tileCount(); }

	// Texture rectangle of one tile (invalid ids fall back to tile 0).
	sf::IntRect rect(int id) const;

private:
	sf::Texture m_texture;
	sf::Vector2u m_tileSize{24, 24};
	sf::Vector2u m_cellSize{32, 24};
	int m_columns = 0;
	int m_rows = 0;
};
