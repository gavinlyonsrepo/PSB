#include "game.hpp"

#include <iostream>

#include "app.hpp"

Game::Game(App& app)
	: State(app),
	  m_player({0, 0}, static_cast<int>(app.tileset().tileSize().x)) {

	const std::string levelPath = m_app.selectedLevelPath();

	if (!m_level.load(levelPath, m_app.tileset().tileCount())) {
		std::cerr << "Failed to load level: " << levelPath << "\n";
		m_app.changeState(StateId::MainMenu); // back to the menu, no window closing
		return;
	}

	m_tileMap.build(m_app.tileset(), m_level);
	m_player.setTilePos(m_level.playerStart());
}

void Game::handleEvent(const sf::Event& event) {
	if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
		m_app.changeState(StateId::MainMenu);
}

void Game::update(sf::Time delta) {
	// isKeyPressed reads global key state, so only react while we have focus
	if (m_app.window().hasFocus()) {
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) m_player.tryMove(0, -1, m_level);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) m_player.tryMove(0, 1, m_level);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) m_player.tryMove(-1, 0, m_level);
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) m_player.tryMove(1, 0, m_level);
	}

	m_player.update(delta);
}

void Game::draw(sf::RenderTarget& target) {
	target.draw(m_tileMap);
	target.draw(m_player);
}
