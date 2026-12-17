#include "animated_tiles.hpp"

#include <cstdint>

void AnimatedTiles::build(const Level& level, const TilesetBundle& bundle) {
	m_animations = &bundle.animations;
	m_cells.clear();
	m_vertices.clear();
	m_vertices.setPrimitiveType(sf::Quads);

	const sf::Vector2u tileSize = bundle.tileset.tileSize();
	const float w = static_cast<float>(tileSize.x);
	const float h = static_cast<float>(tileSize.y);

	for (int y = 0; y < level.height(); ++y) {
		for (int x = 0; x < level.width(); ++x) {
			const TileAnimation* animation = m_animations->find(level.tile(x, y));
			if (!animation) continue;

			const float px = static_cast<float>(x) * w;
			const float py = static_cast<float>(y) * h;
			m_vertices.append(sf::Vertex(sf::Vector2f(px,     py)));
			m_vertices.append(sf::Vertex(sf::Vector2f(px + w, py)));
			m_vertices.append(sf::Vertex(sf::Vector2f(px + w, py + h)));
			m_vertices.append(sf::Vertex(sf::Vector2f(px,     py + h)));
			m_cells.push_back(animation);
		}
	}

	refresh();
}

void AnimatedTiles::update(sf::Time delta) {
	if (m_cells.empty()) return;
	m_time += delta;
	refresh();
}

void AnimatedTiles::refresh() {
	if (!m_animations) return;

	const std::int64_t ms = m_time.asMilliseconds();

	for (std::size_t i = 0; i < m_cells.size(); ++i) {
		const TileAnimation& animation = *m_cells[i];

		const std::size_t step = static_cast<std::size_t>((ms / animation.frameMs) %
		                                                  static_cast<std::int64_t>(animation.frames.size()));
		const sf::IntRect r = m_animations->frameRect(animation.frames[step]);

		const float left = static_cast<float>(r.left);
		const float top = static_cast<float>(r.top);
		const float right = static_cast<float>(r.left + r.width);
		const float bottom = static_cast<float>(r.top + r.height);

		sf::Vertex* quad = &m_vertices[i * 4];
		quad[0].texCoords = sf::Vector2f(left,  top);
		quad[1].texCoords = sf::Vector2f(right, top);
		quad[2].texCoords = sf::Vector2f(right, bottom);
		quad[3].texCoords = sf::Vector2f(left,  bottom);
	}
}

void AnimatedTiles::draw(sf::RenderTarget& target, sf::RenderStates states) const {
	if (m_cells.empty() || !m_animations) return;

	states.texture = &m_animations->texture();
	target.draw(m_vertices, states);
}
