#pragma once

#include <SFML/Graphics.hpp>

#include "level.hpp"
#include "player.hpp"
#include "state.hpp"
#include "tile_map.hpp"

class Game : public State {
public:
	explicit Game(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time delta) override;
	void draw(sf::RenderTarget& target) override;

private:
	Player m_player;
	Level m_level;
	TileMap m_tileMap;
};
