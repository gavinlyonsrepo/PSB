#include "main_menu.hpp"

#include <cassert>

#include "app.hpp"

namespace {
constexpr float kScale = 3.f;       // font is 8x8, so glyphs are 24x24 on screen
constexpr float kLineHeight = 56.f;

const sf::Color kNormal(0, 150, 0);
const sf::Color kSelected(90, 255, 90);
} // namespace

MainMenu::MainMenu(App& app)
	: State(app) {
	// Same order as the MenuOption enum
	m_options = {
		"Start Game",
		"Select Level",
		"Difficulty",
		"Level Editor",
		"Settings",
		"Exit"
	};
	assert(m_options.size() == static_cast<std::size_t>(MenuOption::Count));
}

void MainMenu::handleEvent(const sf::Event& event) {
	if (event.type != sf::Event::KeyPressed) return;

	const auto selected = static_cast<MenuOption>(m_selectedIndex);

	switch (event.key.code) {
		case sf::Keyboard::Up:
			if (m_selectedIndex > 0) --m_selectedIndex;
			break;
		case sf::Keyboard::Down:
			if (m_selectedIndex < static_cast<int>(MenuOption::Count) - 1) ++m_selectedIndex;
			break;
		case sf::Keyboard::Left:
			if (selected == MenuOption::SelectLevel) m_app.cycleLevel(-1);
			else if (selected == MenuOption::Difficulty) m_app.cycleDifficulty(-1);
			break;
		case sf::Keyboard::Right:
			if (selected == MenuOption::SelectLevel) m_app.cycleLevel(1);
			else if (selected == MenuOption::Difficulty) m_app.cycleDifficulty(1);
			break;
		case sf::Keyboard::Enter:
			activate(selected);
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
		case MenuOption::Difficulty:
			m_app.cycleDifficulty(1);
			break;
		case MenuOption::LevelEditor:
			if (m_app.hasLevels()) m_app.changeState(StateId::LevelEditor);
			break;
		case MenuOption::Settings:
			// Placeholder: does nothing yet
			break;
		case MenuOption::Exit:
		default:
			m_app.quit();
			break;
	}
}

void MainMenu::draw(sf::RenderTarget& target) {
	// Layout follows the window size, so a future resolution setting just works
	const float x = static_cast<float>(target.getSize().x) * 0.2f;
	const float y = static_cast<float>(target.getSize().y) * 0.25f;

	for (int i = 0; i < static_cast<int>(m_options.size()); ++i) {
		std::string label = m_options[i];

		switch (static_cast<MenuOption>(i)) {
			case MenuOption::SelectLevel:
				label += ": " + (m_app.hasLevels() ? m_app.selectedLevelName() : std::string("none"));
				break;
			case MenuOption::Difficulty:
				label += std::string(": ") + toString(m_app.difficulty());
				break;
			default:
				break;
		}

		m_app.font().draw(target, label, sf::Vector2f(x, y + i * kLineHeight),
		                  i == m_selectedIndex ? kSelected : kNormal, kScale);
	}
}
