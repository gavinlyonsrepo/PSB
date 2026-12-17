#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "level.hpp"
#include "object_set.hpp"

// The objects (crates, chairs, beds...) standing in the level being played. They block
// the player and the robots. Searching, pushing and destroying them come later.
class Objects {
public:
	// Copies the level's objects. `set` must outlive this object (App owns it).
	void build(const Level& level, const ObjectSet& set, int tileSize);

	bool occupies(int x, int y) const;
	std::vector<sf::Vector2i> tiles() const; // where objects stand (doors must not close on them)

	// Something that destroys everything on a tile (the trash compactor). True if an object was there.
	bool crushAt(sf::Vector2i tile);

	void draw(sf::RenderTarget& target) const;

private:
	const ObjectSet* m_set = nullptr;
	int m_tileSize = 24;
	std::vector<Object> m_objects;
};
