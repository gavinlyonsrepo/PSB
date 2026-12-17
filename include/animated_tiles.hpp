#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "level.hpp"
#include "tile_animations.hpp"
#include "tileset_bundle.hpp"

// Draws the animated version of every tile that has one, on top of the normal
// tile map (which keeps the still picture underneath).
//
// All animations read ONE shared clock. Animations with the same frame time
// therefore always change on the same beat: that keeps the four tiles of the
// HVAC fan in step. Give them different times and they will drift apart.
class AnimatedTiles : public sf::Drawable {
public:
	// Finds the animated squares of the level. Call again after tiles change
	// (a pushed box leaving an animated square...): it is cheap.
	void build(const Level& level, const TilesetBundle& bundle);

	// Advance the clock. Don't call it while the game is paused.
	void update(sf::Time delta);

	bool empty() const { return m_cells.empty(); }

private:
	void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
	void refresh(); // write the texture coordinates of the current frame

	const TileAnimations* m_animations = nullptr; // owned by App's tileset bundle
	std::vector<const TileAnimation*> m_cells;    // cell i is quad i of m_vertices
	sf::VertexArray m_vertices{sf::Quads};
	sf::Time m_time = sf::Time::Zero;
};
