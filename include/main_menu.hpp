#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "menu_option.hpp"
#include "state.hpp"

class MainMenu : public State {
public:
	explicit MainMenu(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time) override {}
	void draw(sf::RenderTarget& target) override;

private:
	void activate(MenuOption option);

	std::vector<std::string> m_options;
	int m_selectedIndex = 0;
};
