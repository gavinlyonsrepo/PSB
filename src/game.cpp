#include "game.hpp"

#include <iostream>

#include "app.hpp"

Game::Game(App& app)
	: State(app),
	  m_player({0, 0}, 24) { // real tile size is set once the level's tileset is known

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

	m_tileMap.build(m_bundle->tileset, m_level);
	m_player = Player(m_level.playerStart(), static_cast<int>(m_bundle->tileset.tileSize().x));
}

void Game::handleEvent(const sf::Event& event) {
	if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
		m_app.changeState(StateId::MainMenu);
}

void Game::update(sf::Time delta) {
	// isKeyPressed reads global key state, so only react while we have focus
	if (m_app.window().hasFocus()) {
		const TileProperties& props = m_bundle->props;
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) m_player.tryMove(0, -1, m_level, props);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) m_player.tryMove(0, 1, m_level, props);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) m_player.tryMove(-1, 0, m_level, props);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) m_player.tryMove(1, 0, m_level, props);
	}

	m_player.update(delta);
}

void Game::draw(sf::RenderTarget& target) {
	target.draw(m_tileMap);
	target.draw(m_player);
}
