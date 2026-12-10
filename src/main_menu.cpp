#include "main_menu.hpp"

#include "app.hpp"

MainMenu::MainMenu(App& app)
	: State(app) {
	m_options = {
		"Start Game",
		"Select Level",
		"Level Editor",
		"Exit"
	};
}

void MainMenu::handleEvent(const sf::Event& event) {
	if (event.type != sf::Event::KeyPressed) return;

	const int selectLevel = static_cast<int>(MenuOption::SelectLevel);

	switch (event.key.code) {
		case sf::Keyboard::Up:
			if (m_selectedIndex > 0) --m_selectedIndex;
			break;
		case sf::Keyboard::Down:
			if (m_selectedIndex < static_cast<int>(MenuOption::Count) - 1) ++m_selectedIndex;
			break;
		case sf::Keyboard::Left:
			if (m_selectedIndex == selectLevel) m_app.cycleLevel(-1);
			break;
		case sf::Keyboard::Right:
			if (m_selectedIndex == selectLevel) m_app.cycleLevel(1);
			break;
		case sf::Keyboard::Enter:
			activate(static_cast<MenuOption>(m_selectedIndex));
			break;
		case sf::Keyboard::Escape:
			m_app.quit();
			break;
		default:
			break;
	}
}

void MainMenu::activate(MenuOption option) {
	switch (option) {
		case MenuOption::StartGame:
			if (m_app.hasLevels()) m_app.changeState(StateId::Game);
			break;
		case MenuOption::SelectLevel:
			m_app.cycleLevel(1); // Enter cycles too, Left/Right go both ways
			break;
		case MenuOption::LevelEditor:
			if (m_app.hasLevels()) m_app.changeState(StateId::LevelEditor);
			break;
		case MenuOption::Exit:
		default:
			m_app.quit();
			break;
	}
}

void MainMenu::draw(sf::RenderTarget& target) {
	for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
		const sf::Color color = (i == m_selectedIndex) ? sf::Color::Yellow : sf::Color::White;
		std::string label = m_options[i];

		if (i == static_cast<int>(MenuOption::SelectLevel))
			label += ": " + (m_app.hasLevels() ? m_app.selectedLevelName() : std::string("none"));

		m_app.font().draw(target, label, sf::Vector2f(100.f, 100.f + i * 40.f), color);
	}
}
