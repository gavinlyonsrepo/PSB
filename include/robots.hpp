#pragma once

#include <SFML/Graphics.hpp>
#include <vector>

#include "difficulty.hpp"
#include "doors.hpp"
#include "level.hpp"
#include "sprite_sheet.hpp"
#include "tile_map.hpp"
#include "objects.hpp"
#include "tile_properties.hpp"

class Compactors;

// The robots of the level being played. The three kinds differ only in a table of numbers
// and a few rules (see Spec in robots.cpp):
//
//  hover bot   10 health. Patrols along its line; on hard it attacks from the start, and being
//              hurt makes it attack. Attacking = straight at the player, 1 damage on touch.
//              Floats over water (tile 204); an EMP over water drowns it.
//  roller bot  20 health. Patrols along its line and never leaves it. Cannot cross water.
//              Pistol: fires when lined up with the player with a clear shot (for now only
//              a message on the console, no bullet and no damage yet).
//  evil bot    50 health. Chases the player from the start on every difficulty, 6 damage on touch.
//              Cannot cross water.
//
// A patrolling robot turns round when something is in the way: the player (who is not hurt),
// a solid tile, a closed door, another robot. An attacking robot that gets stuck waits and looks
// again a few times a second, so it goes through a door as soon as it opens. A destroyed robot leaves a wreck for a few seconds, then vanishes.
class Robots {
public:
	// What the robots need to know about the world each frame.
	struct Context {
		Level& level;                 // the drowning pictures are written into the map
		TileMap& tileMap;
		const TileProperties& props;
		const Doors& doors;
		const Objects& objects;
		const Compactors& compactors;
		sf::Vector2i playerTile;
	};

	struct Result {
		int playerDamage = 0;      // health points the player lost this frame
		bool tilesChanged = false; // the map changed: animated tiles must be rebuilt
	};

	// Creates the robots of the level. Loads the sprite files.
	void build(const Level& level, Difficulty difficulty, int tileSize);

	Result update(sf::Time delta, const Context& context);

	// An EMP went off: hover bots in `area` (in tiles) that are over water drown.
	Result emp(const sf::IntRect& area, const Context& context);

	// For weapons and bombs, later. Hurting a patrolling hover bot makes it attack.
	void damageAt(sf::Vector2i tile, int amount);
	void damageAll(int amount); // testing

	// Something that destroys everything standing on a tile (the trash compactor).
	// Robots are removed at once, no wreck. True if there was one.
	bool crushAt(sf::Vector2i tile);

	// True if a robot stands on (or is walking off) this tile: nobody else can enter it.
	bool occupies(int x, int y) const;
	// The tiles of the working robots (doors stay open for them).
	std::vector<sf::Vector2i> tiles() const;

	int destroyedCount() const { return m_destroyed; }

	void draw(sf::RenderTarget& target) const;

private:
	enum class Mode { Patrol, Attack, Dead, Drowning };

	struct Bot {
		RobotType type = RobotType::Hover;
		Mode mode = Mode::Patrol;
		sf::Vector2i tile;          // the tile it stands on, or is walking to
		sf::Vector2i from;          // the tile it started the current step from
		sf::Vector2i dir{0, -1};    // patrol direction
		sf::Vector2i facing{0, 1};  // the way it looks (the evil bot has a picture set per direction)
		bool stepping = false;
		sf::Time stepTime = sf::Time::Zero;      // how far into the step
		sf::Time pause = sf::Time::Zero;         // waiting after turning round
		sf::Time cooldown = sf::Time::Zero;      // until it may hurt the player again
		sf::Time fireCooldown = sf::Time::Zero;  // until it may fire again
		sf::Time timer = sf::Time::Zero;         // wreck or drowning time
		int health = 10;
		int drownShown = -1;
		bool removed = false;
	};

	static bool isWorking(const Bot& bot) { return bot.mode == Mode::Patrol || bot.mode == Mode::Attack; }
	static bool standsOn(const Bot& bot, sf::Vector2i tile);

	bool isBlocked(const Bot& self, sf::Vector2i tile, const Context& context) const;
	bool canShoot(const Bot& bot, const Context& context) const;
	void updateWorking(Bot& bot, sf::Time delta, const Context& context, Result& result);
	void patrol(Bot& bot, const Context& context);
	void attack(Bot& bot, const Context& context, Result& result);
	void fire(Bot& bot, Result& result);
	void startStep(Bot& bot, sf::Vector2i next);
	void hit(Bot& bot, int amount);
	void startDrowning(Bot& bot, const Context& context, Result& result);
	void updateDrowning(Bot& bot, sf::Time delta, const Context& context, Result& result);
	void showTile(sf::Vector2i at, int tile, const Context& context, Result& result);

	SpriteSheet m_sheets[kRobotTypeCount]; // hover_bot.png, roller_bot.png, evil_bot.png
	bool m_loaded[kRobotTypeCount] = {false, false, false};
	int m_tileSize = 24;
	int m_destroyed = 0;
	std::vector<Bot> m_bots;
};
