
#ifndef PLAYER_HPP
#define PLAYER_HPP

#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>  
#include <vector>


class Player : public sf::RectangleShape {
public:
	Player(sf::Vector2i tilePos, int tileSize);
	void tryMove(int dx, int dy, const std::vector<std::vector<int>>& level);
	void update(sf::Time delta);
	void draw(sf::RenderWindow& window);

private:
	sf::Vector2i m_tilePos;
	sf::Vector2f m_targetPos;
	int m_tileSize;

	sf::Time m_moveDuration = sf::milliseconds(100);
	sf::Time m_moveElapsed = sf::Time::Zero;
	bool m_moving = false;
};

#endif
