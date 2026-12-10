#pragma once

#include <SFML/Graphics.hpp>
#include <string>

// A tileset image laid out as a grid of cells. Each cell is cellSize big;
// the tile itself is the top-left tileSize pixels and the rest of the cell is
// padding. For tileset.png / tilesalpha.png: 32x6072 px, cells of 32x24, tiles
// of 24x24 (the 8x24 black strip is padding) = 1 column x 253 rows.
class Tileset {
public:
	bool load(const std::string& path,
	          sf::Vector2u tileSize = {24, 24},
	          sf::Vector2u cellSize = {32, 24});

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
