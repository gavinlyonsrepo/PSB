#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class LevelSelector {
public:
	explicit LevelSelector(sf::RenderWindow& window);
	std::string run(); // returns the selected level path, or empty string if canceled

private:
	sf::RenderWindow& m_window;
	std::vector<std::string> m_levels;
	int m_selectedIndex = 0;

	void loadLevelList();
	void draw();
	void handleInput();
};
