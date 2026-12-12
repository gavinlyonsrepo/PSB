#include "player.hpp"

#include <algorithm>

Player::Player(sf::Vector2i tilePos, int tileSize)
	: m_tilePos(tilePos), m_tileSize(tileSize) {
	setSize(sf::Vector2f(static_cast<float>(tileSize), static_cast<float>(tileSize)));
	setFillColor(sf::Color::Green);
	setTilePos(tilePos);
}

void Player::setTilePos(sf::Vector2i tilePos) {
	m_tilePos = tilePos;
	m_targetPos = sf::Vector2f(static_cast<float>(tilePos.x * m_tileSize),
	                           static_cast<float>(tilePos.y * m_tileSize));
	setPosition(m_targetPos);
	m_moving = false;
}

void Player::tryMove(int dx, int dy, const Level& level, const TileProperties& props) {
	if (m_moving) return;

	const sf::Vector2i nextTile = m_tilePos + sf::Vector2i(dx, dy);

	// Handles bounds and solid tiles (out of bounds counts as solid).
	if (level.isSolid(nextTile.x, nextTile.y, props)) return;

	m_tilePos = nextTile;
	m_targetPos = sf::Vector2f(static_cast<float>(m_tilePos.x * m_tileSize),
	                           static_cast<float>(m_tilePos.y * m_tileSize));
	m_moveElapsed = sf::Time::Zero;
	m_moving = true;
}

void Player::update(sf::Time delta) {
	if (!m_moving) return;

	m_moveElapsed += delta;
	const float t = std::min(1.f, m_moveElapsed.asSeconds() / m_moveDuration.asSeconds());

	const sf::Vector2f currentPos = getPosition();
	setPosition(currentPos + (m_targetPos - currentPos) * t);

	if (t >= 1.f) {
		setPosition(m_targetPos); // snap to final
		m_moving = false;
	}
}
