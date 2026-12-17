#include "robots.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

#include "app.hpp"
#include "compactors.hpp"

namespace {

// ---- What makes the three robots different. Most numbers are guesses: tune them here. -----------
struct Spec {
	const char* file;      // sprite strip in the sprite folder
	int health;
	bool floats;           // can cross water (tile 204, otherwise solid)
	bool chases;           // can be in attack mode; being hurt starts it
	int meleeDamage;       // health points taken when it touches the player in attack mode
	bool shoots;           // has a pistol
	int wreckFrame;        // picture of the destroyed robot
	bool facingPictures;   // four walking pictures per direction (down, right, up, left)
	sf::Time stepTime;     // time to walk one tile
};

const Spec kSpecs[kRobotTypeCount] = {
	//           file              hp  floats chases melee shoots wreck facing step
	/* hover  */ {"hover_bot.png",  10, true,  true,  1,    false, 4,    false,  sf::milliseconds(300)},
	/* roller */ {"roller_bot.png", 20, false, false, 0,    true,  4,    false,  sf::milliseconds(300)},
	/* evil   */ {"evil_bot.png",   50, false, true,  6,    false, 16,   true,   sf::milliseconds(300)},
};

const Spec& specOf(RobotType type) { return kSpecs[static_cast<int>(type)]; }

// ---- Shared numbers --------------------------------------------------------------------------------
const sf::Time kTurnPause      = sf::milliseconds(150);   // pause after turning round
const sf::Time kStuckRetry     = sf::milliseconds(200);   // how often a robot that is stuck looks again
const sf::Time kTouchCooldown  = sf::milliseconds(1000);  // time between two hits on the player
const sf::Time kWreckTime      = sf::milliseconds(3000);  // how long a wreck stays
const sf::Time kDrownFrameTime = sf::milliseconds(300);   // time per drowning picture

constexpr int kWaterTile = 204;
constexpr int kDrownTiles[3] = {140, 141, 142};           // a drowning hover bot, in order
constexpr int kMovingFrames = 4;                          // walking pictures per cycle

// Roller bot pistol. There are no bullets yet: it only prints a message.
const sf::Time kShotCooldown = sf::milliseconds(1500);    // time between two shots
constexpr int kShotRange = 10;                            // tiles
constexpr int kShotDamage = 1;                            // same as the player's pistol
constexpr bool kApplyShotDamage = false;                  // true = a shot hurts at once, until bullets exist
// -----------------------------------------------------------------------------------------------------

int sign(int value) { return value > 0 ? 1 : -1; }

// evil_bot.png: 4 pictures each for down, right, up, left
int facingGroup(sf::Vector2i facing) {
	if (facing.y > 0) return 0;
	if (facing.x > 0) return 1;
	if (facing.y < 0) return 2;
	return 3;
}

} // namespace

// ------------------------------------------------------------------ setup

void Robots::build(const Level& level, Difficulty difficulty, int tileSize) {
	m_bots.clear();
	m_destroyed = 0;
	m_tileSize = tileSize;

	for (int i = 0; i < kRobotTypeCount; ++i) {
		m_loaded[i] = m_sheets[i].load(spritePath(kSpecs[i].file));
		if (m_loaded[i] && m_sheets[i].frameCount() <= kSpecs[i].wreckFrame)
			std::cerr << kSpecs[i].file << " has " << m_sheets[i].frameCount() << " pictures, expected "
			          << kSpecs[i].wreckFrame + 1 << "\n";
	}

	for (const Robot& robot : level.robots()) {
		const int index = static_cast<int>(robot.type);
		if (!m_loaded[index]) continue;
		const Spec& spec = specOf(robot.type);

		Bot bot;
		bot.type = robot.type;
		bot.tile = bot.from = robot.pos;
		bot.health = spec.health;
		bot.dir = (robot.patrol == Patrol::NorthSouth) ? sf::Vector2i(0, -1) : sf::Vector2i(-1, 0);

		// evil bots hunt from the start on every difficulty; hover bots only on hard
		const bool attackFromStart = (robot.type == RobotType::Evil) || (spec.chases && difficulty == Difficulty::Hard);
		bot.mode = attackFromStart ? Mode::Attack : Mode::Patrol;
		m_bots.push_back(bot);
	}
}

// ------------------------------------------------------------------ queries

bool Robots::standsOn(const Bot& bot, sf::Vector2i tile) {
	if (!isWorking(bot)) return false; // wrecks and drowned robots don't block anything
	return bot.tile == tile || (bot.stepping && bot.from == tile);
}

bool Robots::occupies(int x, int y) const {
	const sf::Vector2i p(x, y);
	for (const Bot& bot : m_bots)
		if (standsOn(bot, p)) return true;
	return false;
}

std::vector<sf::Vector2i> Robots::tiles() const {
	std::vector<sf::Vector2i> result;
	for (const Bot& bot : m_bots)
		if (isWorking(bot)) result.push_back(bot.tile);
	return result;
}

bool Robots::isBlocked(const Bot& self, sf::Vector2i tile, const Context& context) const {
	if (!context.level.inBounds(tile.x, tile.y)) return true;
	if (tile == context.playerTile) return true;
	if (context.doors.blocks(tile.x, tile.y)) return true;
	if (context.objects.occupies(tile.x, tile.y)) return true;
	if (context.compactors.blocks(tile.x, tile.y)) return true;

	// solid tiles stop it, except water for the robots that float over it
	const bool water = context.level.tile(tile.x, tile.y) == kWaterTile;
	if (context.level.isSolid(tile.x, tile.y, context.props) && !(water && specOf(self.type).floats))
		return true;

	for (const Bot& other : m_bots)
		if (&other != &self && standsOn(other, tile)) return true;

	return false;
}

// A clear shot: the player is in the same row or column, close enough, and nothing is in between
// (solid tiles, closed doors, other robots). Bullets fly over water.
bool Robots::canShoot(const Bot& bot, const Context& context) const {
	const sf::Vector2i toPlayer = context.playerTile - bot.tile;
	if ((toPlayer.x != 0) == (toPlayer.y != 0)) return false; // not in line (or on top of it)
	if (std::abs(toPlayer.x) + std::abs(toPlayer.y) > kShotRange) return false;

	const sf::Vector2i step(toPlayer.x == 0 ? 0 : sign(toPlayer.x), toPlayer.y == 0 ? 0 : sign(toPlayer.y));
	for (sf::Vector2i t = bot.tile + step; t != context.playerTile; t += step) {
		const bool water = context.level.tile(t.x, t.y) == kWaterTile;
		if (context.level.isSolid(t.x, t.y, context.props) && !water) return false;
		if (context.doors.blocks(t.x, t.y)) return false;
		if (context.objects.occupies(t.x, t.y)) return false;
		for (const Bot& other : m_bots)
			if (&other != &bot && standsOn(other, t)) return false;
	}
	return true;
}

// ------------------------------------------------------------------ update

Robots::Result Robots::update(sf::Time delta, const Context& context) {
	Result result;

	for (Bot& bot : m_bots) {
		switch (bot.mode) {
			case Mode::Patrol:
			case Mode::Attack:
				updateWorking(bot, delta, context, result);
				break;
			case Mode::Dead:
				bot.timer -= delta;
				if (bot.timer <= sf::Time::Zero) bot.removed = true;
				break;
			case Mode::Drowning:
				updateDrowning(bot, delta, context, result);
				break;
		}
	}

	std::erase_if(m_bots, [](const Bot& bot) { return bot.removed; });
	return result;
}

void Robots::updateWorking(Bot& bot, sf::Time delta, const Context& context, Result& result) {
	const Spec& spec = specOf(bot.type);

	if (bot.cooldown > sf::Time::Zero) bot.cooldown -= delta;
	if (bot.fireCooldown > sf::Time::Zero) bot.fireCooldown -= delta;

	// shooting does not depend on walking: a roller bot fires on the move
	if (spec.shoots && bot.fireCooldown <= sf::Time::Zero && canShoot(bot, context))
		fire(bot, result);

	if (bot.stepping) {
		bot.stepTime += delta;
		if (bot.stepTime < spec.stepTime) return;
		bot.stepping = false; // arrived: decide the next move straight away
		bot.stepTime = sf::Time::Zero;
		bot.from = bot.tile;
	}

	if (bot.pause > sf::Time::Zero) {
		bot.pause -= delta;
		return;
	}

	if (bot.mode == Mode::Patrol) patrol(bot, context);
	else attack(bot, context, result);
}

void Robots::startStep(Bot& bot, sf::Vector2i next) {
	bot.facing = next - bot.tile;
	bot.from = bot.tile;
	bot.tile = next;
	bot.stepping = true;
	bot.stepTime = sf::Time::Zero;
}

// Walk along the patrol line. Anything in the way (the player included, who is not hurt)
// makes it turn round.
void Robots::patrol(Bot& bot, const Context& context) {
	const sf::Vector2i next = bot.tile + bot.dir;

	if (isBlocked(bot, next, context)) {
		bot.dir = -bot.dir;
		bot.pause = kTurnPause;
		return;
	}
	startStep(bot, next);
}

// Straight at the player: along the axis with the bigger distance first, then the other one.
// Walking into the player is the attack. If every way is blocked it waits a moment and looks again.
void Robots::attack(Bot& bot, const Context& context, Result& result) {
	const sf::Vector2i player = context.playerTile;

	const int dx = player.x - bot.tile.x;
	const int dy = player.y - bot.tile.y;
	if (dx == 0 && dy == 0) return;

	sf::Vector2i options[2];
	int count = 0;
	if (std::abs(dx) >= std::abs(dy)) {
		if (dx != 0) options[count++] = sf::Vector2i(sign(dx), 0);
		if (dy != 0) options[count++] = sf::Vector2i(0, sign(dy));
	} else {
		options[count++] = sf::Vector2i(0, sign(dy));
		if (dx != 0) options[count++] = sf::Vector2i(sign(dx), 0);
	}

	for (int i = 0; i < count; ++i) {
		const sf::Vector2i next = bot.tile + options[i];

		if (next == player) { // touching the player: face him and hit
			bot.facing = options[i];
			if (bot.cooldown <= sf::Time::Zero) {
				result.playerDamage += specOf(bot.type).meleeDamage;
				bot.cooldown = kTouchCooldown;
			}
			return;
		}
		if (!isBlocked(bot, next, context)) {
			startStep(bot, next);
			return;
		}
	}

	bot.pause = kStuckRetry; // no way through right now: look again shortly (a door may open, the player may move)
}

// The roller bot's pistol. No bullets and no damage yet, see kApplyShotDamage.
void Robots::fire(Bot& bot, Result& result) {
	bot.fireCooldown = kShotCooldown;

	std::cout << "Roller bot at " << bot.tile.x << "," << bot.tile.y << " fires at the player\n";
	if (kApplyShotDamage) result.playerDamage += kShotDamage;
}

// ------------------------------------------------------------------ damage, EMP

void Robots::hit(Bot& bot, int amount) {
	if (!isWorking(bot)) return;

	bot.health -= amount;
	if (bot.health > 0) {
		if (specOf(bot.type).chases) bot.mode = Mode::Attack; // hurt: it comes for you
		return;
	}

	bot.mode = Mode::Dead;
	bot.stepping = false;
	bot.from = bot.tile;
	bot.timer = kWreckTime;
	++m_destroyed;
}

void Robots::damageAt(sf::Vector2i tile, int amount) {
	for (Bot& bot : m_bots)
		if (standsOn(bot, tile)) hit(bot, amount);
}

void Robots::damageAll(int amount) {
	for (Bot& bot : m_bots) hit(bot, amount);
}

Robots::Result Robots::emp(const sf::IntRect& area, const Context& context) {
	Result result;

	for (Bot& bot : m_bots) {
		if (!isWorking(bot) || !specOf(bot.type).floats || !area.contains(bot.tile)) continue;
		if (context.level.tile(bot.tile.x, bot.tile.y) != kWaterTile) continue; // only over water
		startDrowning(bot, context, result);
	}
	return result;
}

void Robots::showTile(sf::Vector2i at, int tile, const Context& context, Result& result) {
	context.level.setTile(at.x, at.y, tile);
	context.tileMap.setTile(at.x, at.y, tile);
	result.tilesChanged = true;
}

void Robots::startDrowning(Bot& bot, const Context& context, Result& result) {
	bot.mode = Mode::Drowning;
	bot.stepping = false;
	bot.from = bot.tile;
	bot.timer = sf::Time::Zero;
	++m_destroyed;

	showTile(bot.tile, kDrownTiles[0], context, result);
	bot.drownShown = 0;
}

// The map tile under the bot shows the three drowning pictures in turn, then turns back into water.
void Robots::updateDrowning(Bot& bot, sf::Time delta, const Context& context, Result& result) {
	bot.timer += delta;
	const int frame = static_cast<int>(bot.timer.asMicroseconds() / kDrownFrameTime.asMicroseconds());

	if (frame >= 3) {
		showTile(bot.tile, kWaterTile, context, result);
		bot.removed = true;
		return;
	}
	if (frame != bot.drownShown) {
		showTile(bot.tile, kDrownTiles[frame], context, result);
		bot.drownShown = frame;
	}
}

// ------------------------------------------------------------------ drawing

void Robots::draw(sf::RenderTarget& target) const {
	const float tile = static_cast<float>(m_tileSize);

	for (const Bot& bot : m_bots) {
		if (bot.mode == Mode::Drowning) continue; // the map tiles show it

		const Spec& spec = specOf(bot.type);

		int frame;
		float progress = 1.f; // how far the current step has got
		if (bot.mode == Mode::Dead) {
			frame = spec.wreckFrame;
		} else {
			int cycle = 0;
			if (bot.stepping) {
				progress = std::min(1.f, bot.stepTime.asSeconds() / spec.stepTime.asSeconds());
				// each step plays the four pictures once
				cycle = std::min(kMovingFrames - 1, static_cast<int>(progress * static_cast<float>(kMovingFrames)));
			}
			frame = spec.facingPictures ? facingGroup(bot.facing) * kMovingFrames + cycle : cycle;
		}

		const sf::Vector2f from(static_cast<float>(bot.from.x), static_cast<float>(bot.from.y));
		const sf::Vector2f to(static_cast<float>(bot.tile.x), static_cast<float>(bot.tile.y));
		const sf::Vector2f position = (from + (to - from) * progress) * tile;

		const SpriteSheet& sheet = m_sheets[static_cast<int>(bot.type)];
		sf::Sprite sprite(sheet.texture(), sheet.rect(frame));
		sprite.setPosition(std::round(position.x), std::round(position.y)); // whole pixels only
		target.draw(sprite);
	}
}

// A robot that has finished its step onto this tile is destroyed on the spot.
bool Robots::crushAt(sf::Vector2i tile) {
	bool any = false;
	for (Bot& bot : m_bots) {
		if (!isWorking(bot) || bot.stepping || bot.tile != tile) continue;
		bot.removed = true;
		++m_destroyed;
		any = true;
	}
	std::erase_if(m_bots, [](const Bot& bot) { return bot.removed; });
	return any;
}
