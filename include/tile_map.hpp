#pragma once

#include <SFML/Graphics.hpp>

#include "level.hpp"
#include "tileset.hpp"

// Draws a Level's tile layer as one vertex array. The Tileset must outlive it
// (App owns it).
class TileMap : public sf::Drawable, public sf::Transformable {
public:
	void build(const Tileset& tileset, const Level& level);

	// Update a single square (used by the level editor).
	void setTile(int x, int y, int id);

private:
	void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

	const Tileset* m_tileset = nullptr;
	sf::VertexArray m_vertices{sf::Quads};
	int m_width = 0;
};
