#include "level_editor.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>

#include "app.hpp"

LevelEditor::LevelEditor(App& app)
	: State(app),
	  m_levelPath(app.selectedLevelPath()),
	  m_tileSize(static_cast<int>(app.tileset().tileSize().x)) {

	if (std::filesystem::exists(m_levelPath)) {
		if (!m_level.load(m_levelPath, m_app.tileset().tileCount())) {
			// Don't fall back to a blank level here: saving would overwrite the broken file.
			std::cerr << "Editor not opened: fix " << m_levelPath << " first\n";
			m_app.changeState(StateId::MainMenu);
			return;
		}
	} else {
		m_level = Level::blank(10, 10, 9);
	}

	m_tileMap.build(m_app.tileset(), m_level);
	m_view = m_app.window().getDefaultView();
}

void LevelEditor::handleEvent(const sf::Event& event) {
	if (event.type != sf::Event::KeyPressed) return;

	const int tileCount = m_app.tileset().tileCount();

	switch (event.key.code) {
		case sf::Keyboard::Escape:
			m_app.changeState(StateId::MainMenu);
			return;
		case sf::Keyboard::W:
			if (m_cursorY > 0) m_cursorY--;
			break;
		case sf::Keyboard::S:
			if (m_cursorY < m_level.height() - 1) m_cursorY++;
			break;
		case sf::Keyboard::A:
			if (m_cursorX > 0) m_cursorX--;
			break;
		case sf::Keyboard::D:
			if (m_cursorX < m_level.width() - 1) m_cursorX++;
			break;
		case sf::Keyboard::Up:
			m_view.move(0, static_cast<float>(-m_tileSize));
			clampView();
			break;
		case sf::Keyboard::Down:
			m_view.move(0, static_cast<float>(m_tileSize));
			clampView();
			break;
		case sf::Keyboard::Left:
			m_view.move(static_cast<float>(-m_tileSize), 0);
			clampView();
			break;
		case sf::Keyboard::Right:
			m_view.move(static_cast<float>(m_tileSize), 0);
			clampView();
			break;
		case sf::Keyboard::Add:
		case sf::Keyboard::Equal:
			m_selectedTile = (m_selectedTile + 1) % tileCount;
			break;
		case sf::Keyboard::Subtract:
		case sf::Keyboard::Dash:
			m_selectedTile = (m_selectedTile - 1 + tileCount) % tileCount;
			break;
		case sf::Keyboard::Space:
			m_level.setTile(m_cursorX, m_cursorY, m_selectedTile);
			m_tileMap.setTile(m_cursorX, m_cursorY, m_selectedTile);
			break;
		case sf::Keyboard::P:
			m_level.setPlayerStart({m_cursorX, m_cursorY}); // one player per level: this moves it
			break;
		case sf::Keyboard::Enter:
			if (m_level.save(m_levelPath))
				std::cout << "Level saved to " << m_levelPath << "\n";
			break;
		default:
			break;
	}
}

void LevelEditor::draw(sf::RenderTarget& target) {
	// --- World space ---
	target.setView(m_view);
	target.draw(m_tileMap);

	// Only decorate the squares currently in view
	const sf::Vector2f center = m_view.getCenter();
	const sf::Vector2f half = m_view.getSize() / 2.f;
	const int x0 = std::max(0, static_cast<int>((center.x - half.x) / m_tileSize));
	const int y0 = std::max(0, static_cast<int>((center.y - half.y) / m_tileSize));
	const int x1 = std::min(m_level.width() - 1, static_cast<int>((center.x + half.x) / m_tileSize));
	const int y1 = std::min(m_level.height() - 1, static_cast<int>((center.y + half.y) / m_tileSize));

	for (int y = y0; y <= y1; ++y) {
		for (int x = x0; x <= x1; ++x) {
			const sf::Vector2f pos(static_cast<float>(x * m_tileSize), static_cast<float>(y * m_tileSize));
			m_app.font().draw(target, std::to_string(m_level.tile(x, y)),
				pos + sf::Vector2f(4, 2), sf::Color::Green);
		}
	}

	// Markers: P = player start, R = robot, S = secret (a square can show several)
	const sf::Vector2i ps = m_level.playerStart();
	m_app.font().draw(target, "P",
		sf::Vector2f(static_cast<float>(ps.x * m_tileSize), static_cast<float>(ps.y * m_tileSize + 14)),
		sf::Color::Cyan);

	for (const Level::Placement& p : m_level.placements()) {
		const bool robot = (p.kind == Level::PlacementKind::Robot);
		m_app.font().draw(target, robot ? "R" : "S",
			sf::Vector2f(static_cast<float>(p.pos.x * m_tileSize + (robot ? 8 : 16)),
			             static_cast<float>(p.pos.y * m_tileSize + 14)),
			robot ? sf::Color::Red : sf::Color::Magenta);
	}

	// Cursor
	sf::RectangleShape cursor(sf::Vector2f(static_cast<float>(m_tileSize - 2), static_cast<float>(m_tileSize - 2)));
	cursor.setPosition(static_cast<float>(m_cursorX * m_tileSize), static_cast<float>(m_cursorY * m_tileSize));
	cursor.setFillColor(sf::Color::Transparent);
	cursor.setOutlineColor(sf::Color::Red);
	cursor.setOutlineThickness(2);
	target.draw(cursor);

	// --- HUD in screen space ---
	target.setView(target.getDefaultView());

	const sf::Vector2f pos(10.f, static_cast<float>(target.getSize().y) - m_tileSize - 20.f);
	m_app.font().draw(target, "Tile: " + std::to_string(m_selectedTile), pos, sf::Color::Yellow);

	sf::Sprite preview(m_app.tileset().texture(), m_app.tileset().rect(m_selectedTile));
	preview.setPosition(pos.x + 100.f, pos.y);
	target.draw(preview);

	sf::RectangleShape previewBorder(sf::Vector2f(static_cast<float>(m_tileSize), static_cast<float>(m_tileSize)));
	previewBorder.setPosition(pos.x + 100.f, pos.y);
	previewBorder.setFillColor(sf::Color::Transparent);
	previewBorder.setOutlineColor(sf::Color::White);
	previewBorder.setOutlineThickness(1);
	target.draw(previewBorder);
}

void LevelEditor::clampView() {
	const sf::Vector2f viewSize = m_view.getSize();
	sf::Vector2f center = m_view.getCenter();

	const float halfWidth  = viewSize.x / 2.f;
	const float halfHeight = viewSize.y / 2.f;

	const float maxX = static_cast<float>(m_level.width() * m_tileSize) - halfWidth;
	const float maxY = static_cast<float>(m_level.height() * m_tileSize) - halfHeight;

	center.x = std::clamp(center.x, halfWidth,  std::max(halfWidth,  maxX));
	center.y = std::clamp(center.y, halfHeight, std::max(halfHeight, maxY));

	m_view.setCenter(center);
}
