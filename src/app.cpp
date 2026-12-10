#include "app.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>

#include "game.hpp"
#include "level_editor.hpp"
#include "main_menu.hpp"

App::App()
	: m_window(sf::VideoMode(800, 400), "Revenge of the Robots") {
	m_window.setFramerateLimit(60); // one place, covers every state

	if (!m_font.load(assetPath("fonts/c64_font.png")))
		std::cerr << "Failed to load bitmap font\n";

	// The game can't run without its tiles: close the window so run() returns at once.
	if (!m_tileset.load(assetPath("tileset/tileset.png"))) {
		m_window.close();
		return;
	}

	// Same 253 tiles with alpha. Not used by any state yet, so a failure is only a warning.
	if (!m_tilesetAlpha.load(assetPath("tileset/tilesalpha.png")))
		std::cerr << "Warning: tilesalpha.png not loaded\n";

	scanLevels();
	changeState(StateId::MainMenu);
	applyPendingState();
}

void App::run() {
	sf::Clock clock;

	while (m_window.isOpen()) {
		sf::Event event;
		while (m_window.pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				m_window.close();
			else
				m_state->handleEvent(event);
		}

		applyPendingState();
		if (!m_window.isOpen()) break;

		m_state->update(clock.restart());
		if (!m_window.isOpen()) break;

		m_window.clear();
		m_state->draw(m_window);
		m_window.display();
	}
}

void App::changeState(StateId id) {
	m_pending = id;
}

void App::applyPendingState() {
	// Loop: a state's constructor may itself request another change
	// (e.g. Game failing to load its level goes straight back to the menu).
	while (m_pending) {
		const StateId id = *m_pending;
		m_pending.reset();
		m_window.setView(m_window.getDefaultView()); // editor/camera views don't leak

		switch (id) {
			case StateId::MainMenu:    m_state = std::make_unique<MainMenu>(*this);    break;
			case StateId::Game:        m_state = std::make_unique<Game>(*this);        break;
			case StateId::LevelEditor: m_state = std::make_unique<LevelEditor>(*this); break;
		}
	}
}

void App::scanLevels() {
	namespace fs = std::filesystem;
	std::error_code ec;
	for (const auto& entry : fs::directory_iterator(assetPath("levels"), ec)) {
		if (entry.is_regular_file() && entry.path().extension() == ".txt")
			m_levels.push_back({entry.path().stem().string(), entry.path().string()});
	}
	std::sort(m_levels.begin(), m_levels.end(),
		[](const LevelInfo& a, const LevelInfo& b) { return a.name < b.name; });

	if (m_levels.empty())
		std::cerr << "No levels found in " << assetPath("levels") << "\n";
}

void App::cycleLevel(int step) {
	if (m_levels.empty()) return;
	const int n = static_cast<int>(m_levels.size());
	m_selectedLevel = (m_selectedLevel + step + n) % n;
}

std::string App::selectedLevelName() const {
	return m_levels.empty() ? std::string() : m_levels[m_selectedLevel].name;
}

std::string App::selectedLevelPath() const {
	return m_levels.empty() ? std::string() : m_levels[m_selectedLevel].path;
}
