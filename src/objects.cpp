#include "objects.hpp"

#include <algorithm>
#include <iostream>

void Objects::build(const Level& level, const ObjectSet& set, int tileSize) {
	m_set = &set;
	m_tileSize = tileSize;
	m_objects.clear();

	for (const Object& object : level.objects()) {
		if (object.type >= set.count()) {
			std::cerr << "An object at " << object.pos.x << "," << object.pos.y << " uses picture " << object.type
			          << " but objects.png only has " << set.count() << ": left out\n";
			continue;
		}
		m_objects.push_back(object);
	}
}

bool Objects::occupies(int x, int y) const {
	for (const Object& object : m_objects)
		if (object.pos.x == x && object.pos.y == y) return true;
	return false;
}

std::vector<sf::Vector2i> Objects::tiles() const {
	std::vector<sf::Vector2i> result;
	result.reserve(m_objects.size());
	for (const Object& object : m_objects) result.push_back(object.pos);
	return result;
}

bool Objects::crushAt(sf::Vector2i tile) {
	const auto it = std::remove_if(m_objects.begin(), m_objects.end(),
		[&](const Object& object) { return object.pos == tile; });
	const bool found = (it != m_objects.end());
	m_objects.erase(it, m_objects.end());
	return found;
}

void Objects::draw(sf::RenderTarget& target) const {
	if (!m_set) return;

	const float tile = static_cast<float>(m_tileSize);
	for (const Object& object : m_objects) {
		sf::Sprite sprite(m_set->sheet().texture(), m_set->sheet().rect(object.type));
		sprite.setPosition(static_cast<float>(object.pos.x) * tile, static_cast<float>(object.pos.y) * tile);
		target.draw(sprite);
	}
}
