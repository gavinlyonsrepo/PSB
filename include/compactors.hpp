#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "compactor_style.hpp"
#include "level.hpp"
#include "objects.hpp"
#include "robots.hpp"
#include "tile_map.hpp"
#include "tile_properties.hpp"

// The trash compactors of the level being played: open, closing, closed, opening.
//  - normally open; its floor tiles (the hazard ones) look like any floor;
//  - when anything arrives on a floor tile (the player, a robot, an object) it is destroyed
//    and the compactor starts closing;
//  - it stays closed for a while, then opens again.
// The pictures are written into the level's tile map. Closed or half closed, the floor tiles
// cannot be entered.
class Compactors {
public:
	struct Context {
		Level& level;
		TileMap& tileMap;
		const TileProperties& props;
		Robots& robots;
		Objects& objects;
		sf::Vector2i playerTile;
		bool playerArrived; // the player stands still on his tile (he is not in the middle of a step)
	};

	struct Result {
		bool playerCrushed = false;
		bool tilesChanged = false; // the map changed: animated tiles must be rebuilt
	};

	// Finds the compactors of the level. `style` must outlive this object (App's tileset bundle owns it).
	void build(const Level& level, const TileProperties& props, const CompactorStyle& style);

	Result update(sf::Time delta, const Context& context);

	// True if this tile is the floor of a compactor that is not open.
	bool blocks(int x, int y) const;

private:
	enum class State { Open, Closing, Closed, Opening };

	struct Instance {
		const CompactorDef* def = nullptr;
		sf::Vector2i anchor;       // top left tile of the part that changes
		bool floor[4] = {false, false, false, false}; // which of its four tiles destroy what enters them
		State state = State::Open;
		sf::Time timer = sf::Time::Zero;
	};

	static sf::Vector2i cell(const Instance& c, int index); // 0 top left, 1 top right, 2 bottom left, 3 bottom right
	void show(const Instance& c, const std::array<int, 4>& tiles, const Context& context, Result& result);

	const CompactorStyle* m_style = nullptr;
	std::vector<Instance> m_compactors;
};
