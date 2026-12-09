#ifndef GAME_HPP
#define GAME_HPP

#include <SFML/Graphics.hpp>
#include "tile_map.hpp"
#include "player.hpp"
#include <vector>

class Game {
public:
	explicit Game(const std::string& levelPath = "../assets/levels/level1.txt");
	void run();

private:
	void processEvents();
	void update(sf::Time delta);
	void render();

private:
	sf::RenderWindow m_window;
	float m_speed = 100.0f;
	Player m_player;
	std::vector<std::vector<int>> m_level; // store level for movement logic
	TileMap m_tileMap;
};


#endif


