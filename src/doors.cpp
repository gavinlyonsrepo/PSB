#include "doors.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

const char* const kLockNames[] = {"", "RED", "GREEN", "BLUE"}; // indexed by DoorLock

bool hasKey(DoorLock lock, const PlayerState& player) {
	switch (lock) {
		case DoorLock::None:  return true;
		case DoorLock::Red:   return player.keys[RedKey];
		case DoorLock::Green: return player.keys[GreenKey];
		case DoorLock::Blue:  return player.keys[BlueKey];
	}
	return false;
}

// One of the 6 tiles next to the door: the rows above and below a horizontal
// (or elevator) door, the columns left and right of a vertical one, each as long as the door.
bool isAdjacent(const Door& door, sf::Vector2i p) {
	const sf::Vector2i c = door.pos;
	if (door.shape == DoorShape::Vertical)
		return (p.x == c.x - 1 || p.x == c.x + 1) && std::abs(p.y - c.y) <= 1;
	return (p.y == c.y - 1 || p.y == c.y + 1) && std::abs(p.x - c.x) <= 1;
}

bool isInDoorway(const Door& door, sf::Vector2i p) {
	for (const sf::Vector2i& cell : doorCells(door))
		if (cell == p) return true;
	return false;
}

} // namespace

void Doors::build(Level& level, TileMap& tileMap, const DoorStyle& style) {
	m_doors.clear();
	m_style = style.empty() ? nullptr : &style;
	if (!m_style) return;

	for (const Door& door : level.doors()) {
		if (!m_style->has(door.shape)) {
			std::cerr << "A door at " << door.pos.x << "," << door.pos.y
			          << " has no pictures in the .doors file, so it stays as painted\n";
			continue;
		}

		Instance d;
		d.door = door;
		d.lock = door.lock;
		show(d, 0, level, tileMap); // levels start with every door closed
		m_doors.push_back(d);
	}
}

void Doors::show(Instance& d, int frame, Level& level, TileMap& tileMap) {
	d.frame = frame;

	// a door that still needs a key card shows its symbol on one wall piece
	const DoorStyle::Frame tiles = m_style->frame(d.door.shape, d.lock, frame);
	const std::array<sf::Vector2i, 3> cells = doorCells(d.door);
	for (std::size_t i = 0; i < 3; ++i) {
		level.setTile(cells[i].x, cells[i].y, tiles[i]);
		tileMap.setTile(cells[i].x, cells[i].y, tiles[i]);
	}
}

// The player or any robot next to the door or in its doorway keeps it open.
bool Doors::someoneNear(const Door& door, sf::Vector2i playerTile, const std::vector<sf::Vector2i>& robotTiles) const {
	if (isAdjacent(door, playerTile) || isInDoorway(door, playerTile)) return true;

	for (const sf::Vector2i& robot : robotTiles)
		if (isAdjacent(door, robot) || isInDoorway(door, robot)) return true;

	return false;
}

void Doors::update(sf::Time delta, Level& level, TileMap& tileMap, InfoLog& info,
                   sf::Vector2i playerTile, const std::vector<sf::Vector2i>& robotTiles,
                   const std::vector<sf::Vector2i>& objectTiles, const PlayerState& player) {
	if (!m_style) return;

	for (Instance& d : m_doors) {
		const int last = m_style->frameCount(d.door.shape) - 1;

		const bool playerNear = isAdjacent(d.door, playerTile);
		const bool canOpen = hasKey(d.lock, player);

		// told once when the player walks up to a door he cannot open
		if (playerNear && !d.playerWasNear && !canOpen)
			info.add(std::string("YOU NEED THE ") + kLockNames[static_cast<int>(d.lock)] + " KEY CARD");
		d.playerWasNear = playerNear;

		switch (d.state) {
			case State::Closed:
				if (playerNear && canOpen) {
					d.lock = DoorLock::None; // from now on a normal door: no key symbol, no key needed
					d.state = State::Opening;
					show(d, 1, level, tileMap);
					d.timer = m_style->step();
				}
				break;

			case State::Opening:
				d.timer -= delta;
				if (d.timer <= sf::Time::Zero) {
					show(d, d.frame + 1, level, tileMap);
					if (d.frame == last) {
						d.state = State::Open;
						d.timer = m_style->hold();
					} else {
						d.timer = m_style->step();
					}
				}
				break;

			case State::Open:
				if (someoneNear(d.door, playerTile, robotTiles)) {
					d.timer = m_style->hold(); // somebody is here: stay open
					break;
				}
				d.timer -= delta;
				if (d.timer <= sf::Time::Zero) {
					// something left in the doorway (an object tile)? then don't close on it
					const int middleWhenOpen = m_style->frame(d.door.shape, DoorLock::None, last)[1];
					const bool objectInDoorway = std::find(objectTiles.begin(), objectTiles.end(), d.door.pos) != objectTiles.end();
					if (objectInDoorway || level.tile(d.door.pos.x, d.door.pos.y) != middleWhenOpen) {
						d.timer = m_style->retry();
					} else {
						d.state = State::Closing;
						show(d, last - 1, level, tileMap);
						d.timer = m_style->step();
					}
				}
				break;

			case State::Closing:
				d.timer -= delta;
				if (d.timer <= sf::Time::Zero) {
					show(d, d.frame - 1, level, tileMap);
					if (d.frame == 0) d.state = State::Closed;
					else d.timer = m_style->step();
				}
				break;
		}
	}
}

bool Doors::blocks(int x, int y) const {
	const sf::Vector2i p(x, y);

	for (const Instance& d : m_doors) {
		const std::array<sf::Vector2i, 3> cells = doorCells(d.door);
		if (p == cells[0] || p == cells[2]) return true; // the wall pieces on both sides
		if (p == cells[1]) return d.state != State::Open;
	}
	return false;
}
