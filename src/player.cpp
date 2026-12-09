#include "player.hpp"

Player::Player(sf::Vector2i tilePos, int tileSize)
	: m_tilePos(tilePos), m_tileSize(tileSize) {
	setSize(sf::Vector2f(tileSize, tileSize));
	setFillColor(sf::Color::Green);
	m_targetPos = sf::Vector2f(m_tilePos.x * tileSize, m_tilePos.y * tileSize);
	setPosition(m_targetPos);
}

void Player::tryMove(int dx, int dy, const std::vector<std::vector<int>>& level) {
	if (m_moving) return;

	sf::Vector2i nextTile = m_tilePos + sf::Vector2i(dx, dy);

	if (nextTile.y < 0 || nextTile.y >= (int)level.size() ||
		nextTile.x < 0 || nextTile.x >= (int)level[0].size())
		return;

	if (level[nextTile.y][nextTile.x] == 205) return; // wall

	m_tilePos = nextTile;
	m_targetPos = sf::Vector2f(m_tilePos.x * m_tileSize, m_tilePos.y * m_tileSize);
	m_moveElapsed = sf::Time::Zero;
	m_moving = true;
}

void Player::update(sf::Time delta) {
	if (!m_moving) return;

	m_moveElapsed += delta;
	float t = std::min(1.f, m_moveElapsed.asSeconds() / m_moveDuration.asSeconds());

	sf::Vector2f currentPos = getPosition();
	sf::Vector2f newPos = currentPos + (m_targetPos - currentPos) * t;

	setPosition(newPos);

	if (t >= 1.f) {
		setPosition(m_targetPos); // snap to final
		m_moving = false;
	}
}

void Player::draw(sf::RenderWindow& window) {
	window.draw(*this);
}

