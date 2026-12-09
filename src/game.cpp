#include "game.hpp"
#include "level_loader.hpp"
#include "iostream"

Game::Game(const std::string& levelPath)
	: m_window(sf::VideoMode(800, 400), "PETSCII Clone"),
	  m_player({1, 1}, 24)
{
	const int TILE_SIZE = 24;

	if (!LevelLoader::loadLevelFromFile(levelPath, m_level)) {
		std::cerr << "Failed to load level: " << levelPath << "\n";
		m_window.close(); // <- Close window
		return;
	}

	int levelWidth = static_cast<int>(m_level[0].size());
	int levelHeight = static_cast<int>(m_level.size());

	std::vector<int> levelFlat;
	for (const auto& row : m_level) {
		levelFlat.insert(levelFlat.end(), row.begin(), row.end());
	}

	std::string assetPath = "../assets/tileset/tileset.png";
	m_tileMap.load(assetPath, sf::Vector2u(TILE_SIZE, TILE_SIZE), levelFlat.data(), levelWidth, levelHeight);

	m_window.setFramerateLimit(60);
}

void Game::run() {
	sf::Clock clock;
	while (m_window.isOpen()) {
		processEvents();
		sf::Time delta = clock.restart();
		update(delta);
		render();
	}
}

void Game::processEvents() {
	sf::Event event;
	while (m_window.pollEvent(event)) {
		if (event.type == sf::Event::Closed)
			m_window.close();
	}
}

void Game::update(sf::Time delta) {
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) m_player.tryMove(0, -1, m_level);
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) m_player.tryMove(0, 1, m_level);
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) m_player.tryMove(-1, 0, m_level);
	if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) m_player.tryMove(1, 0, m_level);

	if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape))
		m_window.close();

	m_player.update(delta);
}

void Game::render() {
	m_window.clear();
	m_window.draw(m_tileMap);
	m_player.draw(m_window);
	m_window.display();
}



