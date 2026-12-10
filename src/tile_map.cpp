#include "tile_map.hpp"

void TileMap::build(const Tileset& tileset, const Level& level) {
	m_tileset = &tileset;
	m_width = level.width();

	m_vertices.setPrimitiveType(sf::Quads);
	m_vertices.resize(static_cast<std::size_t>(level.width()) * level.height() * 4);

	for (int y = 0; y < level.height(); ++y)
		for (int x = 0; x < level.width(); ++x)
			setTile(x, y, level.tile(x, y));
}

void TileMap::setTile(int x, int y, int id) {
	const sf::Vector2u size = m_tileset->tileSize();
	const sf::IntRect r = m_tileset->rect(id);

	const float px = static_cast<float>(x * static_cast<int>(size.x));
	const float py = static_cast<float>(y * static_cast<int>(size.y));
	const float w = static_cast<float>(size.x);
	const float h = static_cast<float>(size.y);

	sf::Vertex* quad = &m_vertices[(static_cast<std::size_t>(y) * m_width + x) * 4];

	quad[0].position = sf::Vector2f(px,     py);
	quad[1].position = sf::Vector2f(px + w, py);
	quad[2].position = sf::Vector2f(px + w, py + h);
	quad[3].position = sf::Vector2f(px,     py + h);

	const float tu = static_cast<float>(r.left);
	const float tv = static_cast<float>(r.top);
	const float tw = static_cast<float>(r.width);
	const float th = static_cast<float>(r.height);

	quad[0].texCoords = sf::Vector2f(tu,      tv);
	quad[1].texCoords = sf::Vector2f(tu + tw, tv);
	quad[2].texCoords = sf::Vector2f(tu + tw, tv + th);
	quad[3].texCoords = sf::Vector2f(tu,      tv + th);
}

void TileMap::draw(sf::RenderTarget& target, sf::RenderStates states) const {
	if (!m_tileset) return;
	states.transform *= getTransform();
	states.texture = &m_tileset->texture();
	target.draw(m_vertices, states);
}
