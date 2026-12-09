#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "bitmap_font.hpp"
#include "menu_option.hpp"

class MainMenu {
public:
	MainMenu(sf::RenderWindow& window);
	void draw();
    MenuOption run();
	void navigate(int direction);
	MenuOption getSelectedOption() const;
	std::string getSelectedLevelPath() const;
	std::string getSelectedLevelName() const;

private:
	sf::RenderWindow& m_window;
	BitmapFont m_bitmapFont;
	std::vector<std::string> m_options;
	std::vector<std::string> m_levelNames;
	int m_selectedIndex;
	int m_selectedLevelIndex = 0;
	
    void moveUp();
    void moveDown();
};

