#pragma once

#include <SFML/Graphics.hpp>

#include "level.hpp"
#include "player.hpp"
#include "state.hpp"
#include "tile_map.hpp"
#include "tileset_bundle.hpp"

class Game : public State {
public:
	explicit Game(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time delta) override;
	void draw(sf::RenderTarget& target) override;

private:
	Player m_player;
	Level m_level; // this game's own copy: tiles can change while playing (pushed boxes...)
	TileMap m_tileMap;
	TilesetBundle* m_bundle = nullptr; // owned by App
};
