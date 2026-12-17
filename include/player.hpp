#pragma once

#include <SFML/Graphics.hpp>
#include <functional>

#include "player_state.hpp"
#include "sprite_sheet.hpp"

// The player: walks tile by tile, and draws himself from assets/sprites/player.png:
//   frames  0-15  carrying the pistol, 16-31 carrying the plasma cannon; in each set
//                 4 pictures walking down, 4 right, 4 up, 4 left
//   frame   32    dead
class Player {
public:
	// blocked(x, y): true if that tile cannot be entered right now
	// (solid tile, closed door, robot...).
	using BlockedFn = std::function<bool(int, int)>;

	Player(sf::Vector2i tilePos, int tileSize);

	// Loads player.png. Without it a green square is drawn instead. False (with a message) on failure.
	bool loadSprites();

	// Teleport to a tile (used to place the player at the level's start).
	void setTilePos(sf::Vector2i tilePos);

	// The tile the player stands on, or is walking to.
	sf::Vector2i tilePos() const { return m_tilePos; }
	// Top left corner in pixels (the sprite is drawn here).
	sf::Vector2f position() const { return m_position; }
	// In the middle of a step between two tiles.
	bool isMoving() const { return m_moving; }

	void tryMove(int dx, int dy, const BlockedFn& blocked);
	void update(sf::Time delta);

	void draw(sf::RenderTarget& target, Weapon weapon, bool dead) const;

private:
	sf::Vector2i m_tilePos;
	sf::Vector2f m_position;
	sf::Vector2f m_startPos;  // where the current step began
	sf::Vector2f m_targetPos; // where it ends
	int m_tileSize;

	sf::Vector2i m_facing{0, 1}; // the way he looks: starts facing down
	int m_stepCount = 0;         // one walking picture per tile walked

	sf::Time m_moveDuration = sf::milliseconds(100);
	sf::Time m_moveElapsed = sf::Time::Zero;
	bool m_moving = false;

	SpriteSheet m_sprites;
	bool m_hasSprites = false;
};
