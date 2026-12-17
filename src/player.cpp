#include "player.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace {

constexpr int kPicturesPerDirection = 4;
constexpr int kPlasmaFirstFrame = 16; // frames 0-15 pistol, 16-31 plasma cannon
constexpr int kDeadFrame = 32;

// down, right, up, left: the order of the pictures in player.png
int facingGroup(sf::Vector2i facing) {
	if (facing.y > 0) return 0;
	if (facing.x > 0) return 1;
	if (facing.y < 0) return 2;
	return 3;
}

} // namespace

Player::Player(sf::Vector2i tilePos, int tileSize)
	: m_tilePos(tilePos), m_tileSize(tileSize) {
	setTilePos(tilePos);
}

bool Player::loadSprites() {
	m_hasSprites = m_sprites.load(spritePath("player.png"));
	if (m_hasSprites && m_sprites.frameCount() <= kDeadFrame)
		std::cerr << "player.png has " << m_sprites.frameCount() << " pictures, expected "
		          << kDeadFrame + 1 << "\n";
	return m_hasSprites;
}

void Player::setTilePos(sf::Vector2i tilePos) {
	m_tilePos = tilePos;
	m_targetPos = sf::Vector2f(static_cast<float>(tilePos.x * m_tileSize),
	                           static_cast<float>(tilePos.y * m_tileSize));
	m_startPos = m_targetPos;
	m_position = m_targetPos;
	m_moving = false;
}

void Player::tryMove(int dx, int dy, const BlockedFn& blocked) {
	if (m_moving) return;

	// he turns to face the way you press, even if something is in the way
	m_facing = sf::Vector2i(dx, dy);

	const sf::Vector2i nextTile = m_tilePos + sf::Vector2i(dx, dy);
	if (blocked(nextTile.x, nextTile.y)) return;

	m_startPos = m_position;
	m_tilePos = nextTile;
	m_targetPos = sf::Vector2f(static_cast<float>(m_tilePos.x * m_tileSize),
	                           static_cast<float>(m_tilePos.y * m_tileSize));
	m_moveElapsed = sf::Time::Zero;
	m_moving = true;
	++m_stepCount;
}

void Player::update(sf::Time delta) {
	if (!m_moving) return;

	m_moveElapsed += delta;
	const float t = std::min(1.f, m_moveElapsed.asSeconds() / m_moveDuration.asSeconds());

	// Constant speed from where the step began to where it ends. Whole pixels
	// only, so the player and the camera that follows never sit between pixels.
	const sf::Vector2f p = m_startPos + (m_targetPos - m_startPos) * t;
	m_position = sf::Vector2f(std::round(p.x), std::round(p.y));

	if (t >= 1.f) {
		m_position = m_targetPos;
		m_moving = false;
	}
}

void Player::draw(sf::RenderTarget& target, Weapon weapon, bool dead) const {
	if (!m_hasSprites) { // no player.png: a green square
		sf::RectangleShape square(sf::Vector2f(static_cast<float>(m_tileSize), static_cast<float>(m_tileSize)));
		square.setPosition(m_position);
		square.setFillColor(dead ? sf::Color::Red : sf::Color::Green);
		target.draw(square);
		return;
	}

	int frame = kDeadFrame;
	if (!dead) {
		// one walking picture per tile walked; it stays on the last one when he stops
		const int picture = m_stepCount % kPicturesPerDirection;
		const int set = (weapon == Plasma) ? kPlasmaFirstFrame : 0;
		frame = set + facingGroup(m_facing) * kPicturesPerDirection + picture;
	}

	sf::Sprite sprite(m_sprites.texture(), m_sprites.rect(frame));
	sprite.setPosition(m_position);
	target.draw(sprite);
}
