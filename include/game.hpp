#pragma once

#include <SFML/Graphics.hpp>

#include "animated_tiles.hpp"
#include "doors.hpp"
#include "compactors.hpp"
#include "hud.hpp"
#include "info_log.hpp"
#include "level.hpp"
#include "objects.hpp"
#include "player.hpp"
#include "player_state.hpp"
#include "robots.hpp"
#include "state.hpp"
#include "tile_map.hpp"
#include "tileset_bundle.hpp"
#include "virtual_screen.hpp"

class Game : public State {
public:
	explicit Game(App& app);
	~Game() override;

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time delta) override;
	void draw(sf::RenderTarget& target) override;

private:
	sf::Vector2f cameraCenter() const;
	sf::IntRect visibleTiles() const;   // tiles on screen, partly visible ones included
	Robots::Context robotContext();
	Compactors::Context compactorContext();

	// keys
	void handleKey(sf::Keyboard::Key key);
	void handlePausedKey(sf::Keyboard::Key key);
	void debugKey(sf::Keyboard::Key key); // temporary keys for testing
	void useItem();
	void comingSoon(const char* what);
	void endGame(bool won);
	void startDying();
	void crushPlayer(); // the trash compactor got him

	Player m_player;
	VirtualScreen m_screen; // the 320x200 screen scaled to the window
	Level m_level;          // this game's own copy: tiles can change while playing (pushed boxes...)
	TileMap m_tileMap;
	AnimatedTiles m_animated; // animated versions of some tiles, drawn over the tile map
	Doors m_doors;            // sliding doors, written into the tile map as they move
	Robots m_robots;          // the working robots
	Objects m_objects;        // crates, chairs, beds...: sprites that block the way
	Compactors m_compactors;  // trash compactors: open, closing, closed, opening
	TilesetBundle* m_bundle = nullptr; // owned by App

	Hud m_hud;
	PlayerState m_state;
	InfoLog m_info;

	bool m_paused = false;
	bool m_ended = false;
	bool m_playerCrushed = false; // the compactor closed on him: no picture of him is drawn
	bool m_dying = false;        // health ran out: the dead picture shows and the world stands still
	bool m_promptShown = false;  // "press any key" is on the information bar
	sf::Time m_dyingTime = sf::Time::Zero;
	sf::Time m_elapsed = sf::Time::Zero; // game time, stops while paused
	int m_robotsRemaining = 0;
	int m_secretsRemaining = 0;
	int m_testMessage = 0;
};
