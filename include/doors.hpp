#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "door_style.hpp"
#include "info_log.hpp"
#include "level.hpp"
#include "player_state.hpp"
#include "tile_map.hpp"

// All sliding doors of the level being played.
//
// A door has three tiles and is always one of: Closed, Opening, Open, Closing.
//  - it starts opening when the player stands on one of the 6 tiles next to it
//    and has the key card it needs (if any);
//  - it stays open as long as the player or a robot is on those 6 tiles or in the doorway;
//  - when everybody has left it waits a moment, then closes, unless something
//    (an object tile) is in the doorway: then it waits and tries again.
// A door that needed a key card is a normal door from the first time it opens.
// The pictures are written into the level's tile map, like the original game did.
class Doors {
public:
	// Creates the doors of the level and draws them closed.
	// `style` must outlive this object (it belongs to App's tileset bundle).
	void build(Level& level, TileMap& tileMap, const DoorStyle& style);

	// robotTiles: where the working robots are now (they keep a door open, like the player).
	// objectTiles: where objects stand (a door does not close on one).
	void update(sf::Time delta, Level& level, TileMap& tileMap, InfoLog& info,
	            sf::Vector2i playerTile, const std::vector<sf::Vector2i>& robotTiles,
	            const std::vector<sf::Vector2i>& objectTiles, const PlayerState& player);

	// True if a door stops anyone walking onto this tile right now:
	// the two side pieces always, the middle one unless the door is fully open.
	bool blocks(int x, int y) const;

private:
	enum class State { Closed, Opening, Open, Closing };

	struct Instance {
		Door door;
		DoorLock lock = DoorLock::None; // key card still needed; None once the door has been opened
		State state = State::Closed;
		int frame = 0;                  // picture currently shown
		sf::Time timer = sf::Time::Zero;
		bool playerWasNear = false;     // to say "you need the red key card" only once per visit
	};

	void show(Instance& d, int frame, Level& level, TileMap& tileMap);
	bool someoneNear(const Door& door, sf::Vector2i playerTile, const std::vector<sf::Vector2i>& robotTiles) const;

	const DoorStyle* m_style = nullptr;
	std::vector<Instance> m_doors;
};
