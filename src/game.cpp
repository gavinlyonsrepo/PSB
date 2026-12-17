#include "game.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "app.hpp"
#include "game_result.hpp"

namespace {

// The original game's screen: 320x200. The game area is 11 x 7 tiles of 24 px
// at the top left; the information box is below it and the panels to its right
// (both are part of the gamescreen.png frame).
const sf::Vector2u kScreenSize(320, 200);
const sf::IntRect kGameArea(0, 0, 264, 168);

constexpr int kMedkitHealing = 6; // health points a medkit restores (max health is 12)

const char* const kItemNames[kItemCount] = {"MEDKIT", "EMP", "MAGNET", "BOMB"};

} // namespace

Game::Game(App& app)
	: State(app),
	  m_player({0, 0}, 24), // real tile size is set once the level's tileset is known
	  m_screen(kScreenSize) {

	// Discrete actions (use item, pause...) must fire once per key press, not repeat while held.
	m_app.window().setKeyRepeatEnabled(false);

	const std::string levelPath = m_app.selectedLevelPath();

	if (!m_level.load(levelPath)) {
		std::cerr << "Failed to load level: " << levelPath << "\n";
		m_app.changeState(StateId::MainMenu); // back to the menu, no window closing
		return;
	}

	m_bundle = m_app.tilesetBundle(m_level.tilesetFile());
	if (!m_bundle) {
		std::cerr << levelPath << ": cannot load tileset " << m_level.tilesetFile() << "\n";
		m_app.changeState(StateId::MainMenu);
		return;
	}

	if (m_level.maxTileId() >= m_bundle->tileset.tileCount()) {
		std::cerr << levelPath << ": uses tile " << m_level.maxTileId() << " but "
		          << m_level.tilesetFile() << " only has " << m_bundle->tileset.tileCount() << " tiles\n";
		m_app.changeState(StateId::MainMenu);
		return;
	}

	if (!m_hud.load()) {
		m_app.changeState(StateId::MainMenu);
		return;
	}

	m_tileMap.build(m_bundle->tileset, m_level);
	m_animated.build(m_level, *m_bundle);

	m_doors.build(m_level, m_tileMap, m_bundle->doors);
	if (!m_level.doors().empty() && m_bundle->doors.empty())
		std::cerr << levelPath << ": has doors but " << m_level.tilesetFile()
		          << " has no usable .doors file, so they will not work\n";

	m_robots.build(m_level, m_app.difficulty(), static_cast<int>(m_bundle->tileset.tileSize().x));
	m_objects.build(m_level, m_app.objectSet(), static_cast<int>(m_bundle->tileset.tileSize().x));
	m_compactors.build(m_level, m_bundle->props, m_bundle->compactors);
	m_player = Player(m_level.playerStart(), static_cast<int>(m_bundle->tileset.tileSize().x));
	m_player.loadSprites(); // without player.png a green square is drawn
	m_screen.resize(m_app.window().getSize());

	// Until robots can be destroyed and secrets found, everything in the level is still "remaining".
	m_robotsRemaining = static_cast<int>(m_level.robots().size());
	m_secretsRemaining = static_cast<int>(m_level.secrets().size());

	m_info.add(m_level.name().empty() ? "WELCOME TO THE PETSCII ROBOTS" : m_level.name());
}

Game::~Game() {
	m_app.window().setKeyRepeatEnabled(true); // menus and the editor want repeat
}

// ------------------------------------------------------------------ input

void Game::handleEvent(const sf::Event& event) {
	if (event.type == sf::Event::Resized) {
		m_screen.resize(m_app.window().getSize());
		m_app.window().setKeyRepeatEnabled(false); // a recreated window (F11) forgets it
		return;
	}

	if (event.type != sf::Event::KeyPressed) return;

	// dead: once "press any key" is showing, any key goes on to the end screen
	if (m_dying) {
		if (m_promptShown) endGame(false);
		return;
	}

	if (m_paused) handlePausedKey(event.key.code);
	else          handleKey(event.key.code);
}

// Movement (arrow keys) is read every frame in update(); everything here is a single press.
void Game::handleKey(sf::Keyboard::Key key) {
	switch (key) {
		case sf::Keyboard::Escape:
			m_paused = true;
			m_info.add("PAUSED, QUIT? (Y/N)");
			break;

		case sf::Keyboard::R: m_state.nextWeapon(); break;
		case sf::Keyboard::T: m_state.nextItem(); break;
		case sf::Keyboard::Space: useItem(); break;

		case sf::Keyboard::Z: comingSoon("SEARCH"); break;
		case sf::Keyboard::M: comingSoon("MOVE"); break;
		case sf::Keyboard::Tab: comingSoon("AUTOMAP"); break;

		// WASD fires the weapon in that direction (TODO)
		case sf::Keyboard::W:
		case sf::Keyboard::A:
		case sf::Keyboard::S:
		case sf::Keyboard::D:
			comingSoon("FIRE");
			break;

		default:
			debugKey(key);
			break;
	}
}

void Game::handlePausedKey(sf::Keyboard::Key key) {
	if (key == sf::Keyboard::Y) {
		m_app.changeState(StateId::MainMenu); // abort: back to the menu
	} else if (key == sf::Keyboard::N) {
		m_paused = false;
		m_info.add("RESUMING");
	}
}

// Temporary: lets you see every panel state without the game rules existing yet.
//   1 2 3 red green blue key   - = health   F5 give everything   F6 back to the start
//   F7 sample message   F8 win the game (health 0 loses it)
void Game::debugKey(sf::Keyboard::Key key) {
	switch (key) {
		case sf::Keyboard::Num1: m_state.keys[RedKey] = !m_state.keys[RedKey]; break;
		case sf::Keyboard::Num2: m_state.keys[GreenKey] = !m_state.keys[GreenKey]; break;
		case sf::Keyboard::Num3: m_state.keys[BlueKey] = !m_state.keys[BlueKey]; break;

		case sf::Keyboard::Dash:
		case sf::Keyboard::Subtract:
			m_state.changeHealth(-1);
			break;
		case sf::Keyboard::Equal:
		case sf::Keyboard::Add:
			m_state.changeHealth(1);
			break;

		case sf::Keyboard::F5:
			m_state.hasWeapon[Plasma] = true;
			m_state.ammo[Pistol] = 100;
			m_state.ammo[Plasma] = 20;
			m_state.items[Medkit] = 12;
			m_state.items[Emp] = 3;
			m_state.items[Magnet] = 3;
			m_state.items[Bomb] = 5;
			m_state.keys[RedKey] = m_state.keys[GreenKey] = m_state.keys[BlueKey] = true;
			m_info.add("DEBUG: GAVE YOU EVERYTHING");
			break;
		case sf::Keyboard::F6:
			m_state = PlayerState();
			m_info.add("DEBUG: BACK TO THE START");
			break;

		case sf::Keyboard::F7: {
			static const char* const messages[] = {
				"YOU FOUND A KEY CARD!",
				"SEARCHING.......",
				"YOU FOUND A MEDKIT!",
				"THAT CANNOT BE MOVED.",
			};
			m_info.add(messages[m_testMessage++ % 4]);
			break;
		}

		case sf::Keyboard::F8:
			endGame(true);
			break;

		case sf::Keyboard::F9: // hurt every robot by 3 (stands in for weapons until they exist)
			m_robots.damageAll(3);
			m_info.add("DEBUG: HURT THE ROBOTS");
			break;

		case sf::Keyboard::F10: // destroy every robot at once (an evil bot has 50 health)
			m_robots.damageAll(1000);
			m_info.add("DEBUG: DESTROYED THE ROBOTS");
			break;

		default:
			break;
	}
}

void Game::comingSoon(const char* what) {
	m_info.add(std::string(what) + ": COMING SOON");
}

void Game::useItem() {
	if (m_state.items[m_state.item] <= 0) {
		m_info.add("YOU HAVE NO ITEMS");
		return;
	}

	switch (m_state.item) {
		case Medkit:
			if (m_state.health >= PlayerState::kMaxHealth) {
				m_info.add("YOU ARE ALREADY HEALTHY");
				return;
			}
			--m_state.items[Medkit];
			m_state.changeHealth(kMedkitHealing);
			m_info.add("YOU USED A MEDKIT");
			break;

		case Emp: {
			--m_state.items[Emp];
			// affects the robots on screen: hover bots over water drown
			const Robots::Result result = m_robots.emp(visibleTiles(), robotContext());
			if (result.tilesChanged) m_animated.build(m_level, *m_bundle);
			m_info.add("EMP ACTIVATED");
			break;
		}

		default:
			comingSoon(kItemNames[m_state.item]); // magnet and bomb come later
			return;
	}

	// used the last one: move on to another item if the player has any
	if (m_state.items[m_state.item] == 0) m_state.nextItem();
}

// ------------------------------------------------------------------ game flow

void Game::endGame(bool won) {
	if (m_ended) return;
	m_ended = true;

	GameResult result;
	result.won = won;
	result.scenario = m_app.selectedLevelName();
	result.elapsedSeconds = static_cast<int>(m_elapsed.asSeconds());
	result.robotsRemaining = std::max(0, m_robotsRemaining - m_robots.destroyedCount());
	result.secretsRemaining = m_secretsRemaining;
	result.difficulty = m_app.difficulty();

	m_app.setResult(result);
	m_app.changeState(StateId::GameOver);
}

void Game::update(sf::Time delta) {
	if (m_paused || m_ended) return; // the game timer stops with the game

	if (m_dying) { // the world stands still while he lies there
		m_dyingTime += delta;
		if (!m_promptShown && m_dyingTime >= sf::seconds(2.f)) {
			m_info.add("PRESS ANY KEY TO CONTINUE");
			m_promptShown = true;
		}

		// the animations and the compactor that crushed him carry on
		m_animated.update(delta);
		if (m_compactors.update(delta, compactorContext()).tilesChanged) m_animated.build(m_level, *m_bundle);
		return;
	}

	m_elapsed += delta;
	m_animated.update(delta); // stops with the game when paused

	// isKeyPressed reads global key state, so only react while we have focus
	if (m_app.window().hasFocus()) {
		// what stops the player: solid tiles and closed doors (later robots and objects too)
		const auto blocked = [this](int x, int y) {
			return m_level.isSolid(x, y, m_bundle->props) || m_doors.blocks(x, y) || m_robots.occupies(x, y) ||
			       m_objects.occupies(x, y) || m_compactors.blocks(x, y);
		};
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))    m_player.tryMove(0, -1, blocked);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  m_player.tryMove(0, 1, blocked);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))  m_player.tryMove(-1, 0, blocked);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) m_player.tryMove(1, 0, blocked);
	}

	m_player.update(delta);

	const Robots::Result robots = m_robots.update(delta, robotContext());
	if (robots.playerDamage > 0) m_state.changeHealth(-robots.playerDamage);
	if (robots.tilesChanged) m_animated.build(m_level, *m_bundle); // the animated overlay must follow the map

	const Compactors::Result compactors = m_compactors.update(delta, compactorContext());
	if (compactors.playerCrushed) crushPlayer();
	if (compactors.tilesChanged) m_animated.build(m_level, *m_bundle);

	m_doors.update(delta, m_level, m_tileMap, m_info, m_player.tilePos(), m_robots.tiles(), m_objects.tiles(), m_state);

	if (m_state.health <= 0) startDying();
}

// ------------------------------------------------------------------ drawing

// Centre the camera on the player, but never show past the edge of the level.
// A level smaller than the game area is centred in it.
sf::Vector2f Game::cameraCenter() const {
	const float tile = static_cast<float>(m_bundle->tileset.tileSize().x);
	const sf::Vector2f view(static_cast<float>(kGameArea.width), static_cast<float>(kGameArea.height));
	const sf::Vector2f world(static_cast<float>(m_level.width()) * tile,
	                         static_cast<float>(m_level.height()) * tile);

	sf::Vector2f c = m_player.position() + sf::Vector2f(tile / 2.f, tile / 2.f);

	c.x = (world.x <= view.x) ? world.x / 2.f : std::clamp(c.x, view.x / 2.f, world.x - view.x / 2.f);
	c.y = (world.y <= view.y) ? world.y / 2.f : std::clamp(c.y, view.y / 2.f, world.y - view.y / 2.f);

	// whole pixels only, or the scaled picture would shimmer
	return sf::Vector2f(std::round(c.x), std::round(c.y));
}

void Game::draw(sf::RenderTarget& target) {
	// 1. the frame (opaque black over the game area, so it goes first)
	target.setView(m_screen.view());
	m_hud.drawFrame(target);

	// 2. the world, clipped to the game area
	target.setView(m_screen.areaView(kGameArea, cameraCenter()));
	target.draw(m_tileMap);
	target.draw(m_animated);
	m_objects.draw(target);
	m_robots.draw(target);
	if (!m_playerCrushed) m_player.draw(target, static_cast<Weapon>(m_state.weapon), m_dying);

	// 3. panels and information box on top
	target.setView(m_screen.view());
	m_hud.drawPanels(target, m_state, m_info, m_app.font());
}

Robots::Context Game::robotContext() {
	return Robots::Context{m_level, m_tileMap, m_bundle->props, m_doors, m_objects, m_compactors, m_player.tilePos()};
}

// The tiles inside the game area, including ones that are only partly on screen.
sf::IntRect Game::visibleTiles() const {
	const sf::Vector2f c = cameraCenter();
	const float tile = static_cast<float>(m_bundle->tileset.tileSize().x);

	const int left = static_cast<int>(std::floor((c.x - static_cast<float>(kGameArea.width) / 2.f) / tile));
	const int top = static_cast<int>(std::floor((c.y - static_cast<float>(kGameArea.height) / 2.f) / tile));
	const int right = static_cast<int>(std::ceil((c.x + static_cast<float>(kGameArea.width) / 2.f) / tile));
	const int bottom = static_cast<int>(std::ceil((c.y + static_cast<float>(kGameArea.height) / 2.f) / tile));
	return sf::IntRect(left, top, right - left, bottom - top);
}

// Health ran out: show the dead picture, say so, and after two seconds ask for a key press.
void Game::startDying() {
	if (m_dying) return;
	m_dying = true;
	m_dyingTime = sf::Time::Zero;
	m_info.add("GAME OVER : YOU DIED");
}

Compactors::Context Game::compactorContext() {
	// a crushed player no longer counts as standing on the compactor
	const sf::Vector2i player = m_playerCrushed ? sf::Vector2i(-1, -1) : m_player.tilePos();
	return Compactors::Context{m_level, m_tileMap, m_bundle->props, m_robots, m_objects, player, !m_player.isMoving()};
}

// The trash compactor closed on the player: he dies on the spot, the same death sequence follows.
void Game::crushPlayer() {
	m_playerCrushed = true;
	m_state.health = 0;
	startDying();
}
