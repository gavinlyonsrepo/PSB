#include "tileset.hpp"

#include <iostream>

bool Tileset::load(const std::string& path, sf::Vector2u tileSize) {
	if (!m_texture.loadFromFile(path)) {
		std::cerr << "Failed to load tileset: " << path << "\n";
		return false;
	}
	m_texture.setSmooth(false);

	if (tileSize.x== 0 || tileSize.y == 0 ||
	    tileSize.x != 24 || tileSize.y != 24) {
		std::cerr << "Bad tileset geometry for " << path << "\n";
		return false;
	}

	m_tileSize = tileSize;

	const sf::Vector2u tex = m_texture.getSize();
	m_columns = static_cast<int>(tex.x / tileSize.x);
	m_rows    = static_cast<int>(tex.y / tileSize.y);

	if (m_columns == 0 || m_rows == 0) {
		std::cerr << "Tileset image too small: " << path << "\n";
		return false;
	}
	return true;
}

sf::IntRect Tileset::rect(int id) const {
	if (!isValidId(id)) id = 0;

	const int col = id % m_columns;
	const int row = id / m_columns;

	return sf::IntRect(col * static_cast<int>(m_tileSize.x),
	                   row * static_cast<int>(m_tileSize.y),
	                   static_cast<int>(m_tileSize.x),
	                   static_cast<int>(m_tileSize.y));
}
