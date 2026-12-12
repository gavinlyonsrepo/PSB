#pragma once

#include <SFML/Graphics.hpp>

#include "level.hpp"
#include "tile_properties.hpp"

class Player : public sf::RectangleShape {
public:
	Player(sf::Vector2i tilePos, int tileSize);

	// Teleport to a tile (used to place the player at the level's start).
	void setTilePos(sf::Vector2i tilePos);

	void tryMove(int dx, int dy, const Level& level, const TileProperties& props);
	void update(sf::Time delta);

private:
	sf::Vector2i m_tilePos;
	sf::Vector2f m_targetPos;
	int m_tileSize;

	sf::Time m_moveDuration = sf::milliseconds(100);
	sf::Time m_moveElapsed = sf::Time::Zero;
	bool m_moving = false;
};
