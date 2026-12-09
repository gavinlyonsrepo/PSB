#include "level_editor.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

LevelEditor::LevelEditor(sf::RenderWindow& window, const std::string& levelFile)
	: m_window(window), m_bitmapFont(), m_levelPath(levelFile),
	  m_viewOffsetX(0), m_viewOffsetY(0) {

	if (!m_bitmapFont.load("../assets/fonts/c64_font.png")) {
		std::cerr << "Failed to load font\n";
		return;
	}

	if (!m_tileset.loadFromFile("../assets/tileset/tileset.png")) {
		std::cerr << "Failed to load tileset.png\n";
		return;
	}
	
	std::ifstream file(levelFile);
	if (file) {
		m_grid.clear();
		std::string line;
		while (std::getline(file, line)) {
			std::istringstream iss(line);
			std::vector<int> row;
			int tile;
			while (iss >> tile)
				row.push_back(tile);
			if (!row.empty())
				m_grid.push_back(row);
		}

		if (!m_grid.empty()) {
			m_rows = static_cast<int>(m_grid.size());
			m_cols = static_cast<int>(m_grid[0].size());
		} else {
			std::cerr << "Level file is empty: " << levelFile << "\n";
			m_grid = std::vector<std::vector<int>>(m_rows, std::vector<int>(m_cols, 9));
		}
	} else {
		std::cerr << "Failed to open level: " << levelFile << "\n";
		m_grid = std::vector<std::vector<int>>(m_rows, std::vector<int>(m_cols, 9));
	}
	m_view = m_window.getDefaultView();
}

void LevelEditor::run() {
	m_window.setFramerateLimit(60);
	while (m_window.isOpen()) {
		handleInput();
		draw();
	}
}

void LevelEditor::handleInput() {
	sf::Event event;
	while (m_window.pollEvent(event)) {
		if (event.type == sf::Event::Closed)
			m_window.close();

		if (event.type == sf::Event::KeyPressed) {
			switch (event.key.code) {
				case sf::Keyboard::Escape:
					m_window.close();
					return;
				case sf::Keyboard::W:
					if (m_cursorY > 0) m_cursorY--;
					break;
				case sf::Keyboard::S:
					if (m_cursorY < m_rows - 1) m_cursorY++;
					break;
				case sf::Keyboard::A:
					if (m_cursorX > 0) m_cursorX--;
					break;
				case sf::Keyboard::D:
					if (m_cursorX < m_cols - 1) m_cursorX++;
					break;
				case sf::Keyboard::Up:
					m_view.move(0, -m_tileSize);
					clampView();
					break;
				case sf::Keyboard::Down:
					m_view.move(0, m_tileSize);
					clampView();
					break;
				case sf::Keyboard::Left:
					m_view.move(-m_tileSize, 0);
					clampView();
					break;
				case sf::Keyboard::Right:
					m_view.move(m_tileSize, 0);
					clampView();
					break;
				case sf::Keyboard::Add:
				case sf::Keyboard::Equal:
					m_selectedTile = (m_selectedTile + 1) % 256;
					break;
				case sf::Keyboard::Subtract:
				case sf::Keyboard::Dash:
					m_selectedTile = (m_selectedTile - 1 + 256) % 256;
					break;
				case sf::Keyboard::Space:
					m_grid[m_cursorY][m_cursorX] = m_selectedTile;
					break;
				case sf::Keyboard::Enter:
					saveLevel(m_levelPath);
					break;
				default:
					break;
			}
		}
	}
}

void LevelEditor::draw() {
	m_window.clear();

	// --- Draw tile map in world space ---
	sf::View view;
	view.reset(sf::FloatRect(0, 0, static_cast<float>(m_window.getSize().x), static_cast<float>(m_window.getSize().y)));
	m_window.setView(m_view);

	const int tilesPerColumn = m_tileset.getSize().y / m_tileSize;

	for (int y = 0; y < m_rows; ++y) {
		for (int x = 0; x < m_cols; ++x) {
			int tileID = m_grid[y][x];

			sf::Sprite sprite;
			sprite.setTexture(m_tileset);

			int tu = 0;
			int tv = tileID;

			if (tv < tilesPerColumn) {
				sprite.setTextureRect(sf::IntRect(tu * m_tileSize, tv * m_tileSize, m_tileSize, m_tileSize));
				sprite.setPosition(static_cast<float>(x * m_tileSize), static_cast<float>(y * m_tileSize));
				m_window.draw(sprite);
			}

			std::string val = std::to_string(tileID);
			m_bitmapFont.draw(m_window, val, sprite.getPosition() + sf::Vector2f(4, 2), sf::Color::Green);
		}
	}

	// --- Draw cursor ---
	sf::RectangleShape cursor(sf::Vector2f(m_tileSize - 2, m_tileSize - 2));
	cursor.setPosition(m_cursorX * m_tileSize, m_cursorY * m_tileSize);
	cursor.setFillColor(sf::Color::Transparent);
	cursor.setOutlineColor(sf::Color::Red);
	cursor.setOutlineThickness(2);
	m_window.draw(cursor);

	// --- Switch to HUD (UI) space for overlay text/sprite ---
	m_window.setView(m_window.getDefaultView());
	

	sf::Vector2f pos(10.f, static_cast<float>(m_window.getSize().y) - m_tileSize - 20.f);
	m_bitmapFont.draw(m_window, "Tile: " + std::to_string(m_selectedTile), pos, sf::Color::Yellow);

	if (m_selectedTile < tilesPerColumn) {
		sf::Sprite previewSprite;
		previewSprite.setTexture(m_tileset);
		previewSprite.setTextureRect(sf::IntRect(0, m_selectedTile * m_tileSize, m_tileSize, m_tileSize));
		previewSprite.setPosition(pos.x + 100.f, pos.y);
		m_window.draw(previewSprite);

		sf::RectangleShape previewBorder(sf::Vector2f(m_tileSize, m_tileSize));
		previewBorder.setPosition(pos.x + 100.f, pos.y);
		previewBorder.setFillColor(sf::Color::Transparent);
		previewBorder.setOutlineColor(sf::Color::White);
		previewBorder.setOutlineThickness(1);
		m_window.draw(previewBorder);
	}

	m_window.display();
}


void LevelEditor::saveLevel(const std::string& filename) {
	std::ofstream file(filename);
	if (!file) {
		std::cerr << "Failed to save level.\n";
		return;
	}

	for (const auto& row : m_grid) {
		for (std::size_t i = 0; i < row.size(); ++i) {
			file << row[i];
			if (i != row.size() - 1)
				file << ' ';
		}
		file << '\n';
	}

	std::cout << "Level saved to " << filename << "\n";
}

void LevelEditor::clampView() {
	sf::Vector2f viewSize = m_view.getSize();
	sf::Vector2f center = m_view.getCenter();

	const float halfWidth  = viewSize.x / 2.f;
	const float halfHeight = viewSize.y / 2.f;

	const float maxX = static_cast<float>(m_cols * m_tileSize) - halfWidth;
	const float maxY = static_cast<float>(m_rows * m_tileSize) - halfHeight;

	const float minX = halfWidth;
	const float minY = halfHeight;

	center.x = std::clamp(center.x, minX, std::max(minX, maxX));
	center.y = std::clamp(center.y, minY, std::max(minY, maxY));

	m_view.setCenter(center);
}

