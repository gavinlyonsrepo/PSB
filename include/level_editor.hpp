#pragma once

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>
#include "bitmap_font.hpp"
#include <sstream>
#include "tile_map.hpp"

class LevelEditor {
public:
	LevelEditor(sf::RenderWindow& window, const std::string& levelFile);
	void run();

private:
	sf::RenderWindow& m_window;
	BitmapFont m_bitmapFont;

	std::vector<std::vector<int>> m_grid;
	int m_cursorX = 0;
	int m_cursorY = 0;
	int m_tileSize = 24;
	sf::Texture m_tileset;
	int m_rows = 10;
	int m_cols = 10;
	int m_selectedTile = 1; // Default tile value to place
	std::string m_levelPath;
	int m_viewOffsetX = 0; // Implement a camera offset X (viewport)
	int m_viewOffsetY = 0; // Implement a camera offset Y (viewport)
	sf::View m_view;

	void draw();
	void handleInput();
	void saveLevel(const std::string& filename);
	void clampView();
};
