#include "main_menu.hpp"
#include <iostream>
#include "bitmap_font.hpp"


MainMenu::MainMenu(sf::RenderWindow& window)
	: m_window(window), m_selectedIndex(0) {

	if (!m_bitmapFont.load("../assets/fonts/c64_font.png")) {
		std::cerr << "Failed to load bitmap font\n";
	}

	m_options = {
		"Start Game",
		"Select Level",
		"Level Editor",
		"Exit"
	};

	m_levelNames = {
		"Level 1", "Level 2", "Level 3"
		// Add more as needed
	};
}

void MainMenu::draw() {
	m_window.clear();

	for (std::size_t i = 0; i < m_options.size(); ++i) {
		sf::Color color = (i == m_selectedIndex) ? sf::Color::Yellow : sf::Color::White;
		sf::Vector2f position(100.f, 100.f + i * 40.f);
       std::string label = m_options[i];
		if (i == static_cast<int>(MenuOption::SelectLevel)) {
			label += ": " + m_levelNames[m_selectedLevelIndex];
		}
		m_bitmapFont.draw(m_window, label, position, color);
			}

	m_window.display();
}


void MainMenu::moveUp() {
	if (m_selectedIndex > 0)
		m_selectedIndex--;
}

void MainMenu::moveDown() {
	if (m_selectedIndex < static_cast<int>(MenuOption::Count) - 1)
		m_selectedIndex++;
}

std::string MainMenu::getSelectedLevelPath() const {
	switch (m_selectedLevelIndex) {
		case 0: return "../assets/levels/level1.txt";
		case 1: return "../assets/levels/level2.txt";
		case 2: return "../assets/levels/level3.txt";
		default: return "../assets/levels/level1.txt";
	}
}

MenuOption MainMenu::run() {
	sf::Clock clock;

	while (m_window.isOpen()) {
		sf::Event event;
		while (m_window.pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				m_window.close();

			if (event.type == sf::Event::KeyPressed) {
				switch (event.key.code) {
					case sf::Keyboard::Up:
						moveUp();
						break;
					case sf::Keyboard::Down:
						moveDown();
						break;
					case sf::Keyboard::Left:
						if (m_selectedIndex == static_cast<int>(MenuOption::SelectLevel)) {
							m_selectedLevelIndex = (m_selectedLevelIndex - 1 + m_levelNames.size()) % m_levelNames.size();
						}
						break;
					case sf::Keyboard::Right:
						if (m_selectedIndex == static_cast<int>(MenuOption::SelectLevel)) {
							m_selectedLevelIndex = (m_selectedLevelIndex + 1) % m_levelNames.size();
						}
						break;
					case sf::Keyboard::Enter:
						return static_cast<MenuOption>(m_selectedIndex);
					default:
						break;
				}
			}

		}
		draw();
	}
	return MenuOption::Exit;
}

std::string MainMenu::getSelectedLevelName() const {
	if (m_selectedLevelIndex >= 0 && m_selectedLevelIndex < static_cast<int>(m_levelNames.size())) {
		return m_levelNames[m_selectedLevelIndex];
	}
	return "level1"; // fallback default
}
