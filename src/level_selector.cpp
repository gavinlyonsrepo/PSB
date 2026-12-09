#include "level_selector.hpp"
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

LevelSelector::LevelSelector(sf::RenderWindow& window)
	: m_window(window) {
	loadLevelList();
}

void LevelSelector::loadLevelList() {
	const std::string levelDir = "assets/levels";
	for (const auto& entry : fs::directory_iterator(levelDir)) {
		if (entry.is_regular_file() && entry.path().extension() == ".txt") {
			m_levels.push_back(entry.path().string());
		}
	}
}

std::string LevelSelector::run() {
	while (m_window.isOpen()) {
		handleInput();
		m_window.clear(sf::Color::Black);
		draw();
		m_window.display();
		if (!m_levels.empty()) {
			return m_levels[m_selectedIndex]; // for now, instantly return first
		}
	}
	return {};
}

void LevelSelector::handleInput() {
	sf::Event event;
	while (m_window.pollEvent(event)) {
		if (event.type == sf::Event::Closed)
			m_window.close();
		if (event.type == sf::Event::KeyPressed) {
			if (event.key.code == sf::Keyboard::Escape)
				m_window.close();
			else if (event.key.code == sf::Keyboard::Enter && !m_levels.empty())
				return;
			else if (event.key.code == sf::Keyboard::Up)
				m_selectedIndex = (m_selectedIndex - 1 + m_levels.size()) % m_levels.size();
			else if (event.key.code == sf::Keyboard::Down)
				m_selectedIndex = (m_selectedIndex + 1) % m_levels.size();
		}
	}
}

void LevelSelector::draw() {
	sf::Font font;
	if (!font.loadFromFile("assets/fonts/Roboto-Regular.ttf")) return;

	for (std::size_t i = 0; i < m_levels.size(); ++i) {
		sf::Text text(fs::path(m_levels[i]).filename().string(), font, 24);
		text.setPosition(100, 100 + static_cast<float>(i * 30));
		text.setFillColor(i == m_selectedIndex ? sf::Color::Yellow : sf::Color::White);
		m_window.draw(text);
	}
}
