#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "level.hpp"
#include "state.hpp"
#include "tile_map.hpp"

class LevelEditor : public State {
public:
	explicit LevelEditor(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time) override {}
	void draw(sf::RenderTarget& target) override;

private:
	void clampView();

	std::string m_levelPath;
	int m_tileSize; // taken from the tileset
	Level m_level;
	TileMap m_tileMap;
	sf::View m_view;

	int m_cursorX = 0;
	int m_cursorY = 0;
	int m_selectedTile = 1; // tile value to place
};
