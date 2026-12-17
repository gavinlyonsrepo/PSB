#pragma once

#include <SFML/Graphics.hpp>

#include "game_result.hpp"
#include "state.hpp"
#include "virtual_screen.hpp"

// "You win!" / "You lose!" screen (assets/images/gameover.png, 320x200) with the
// scenario, elapsed time, robots and secrets remaining and the difficulty.
// Space, Enter or Escape goes back to the main menu.
class EndScreen : public State {
public:
	explicit EndScreen(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time delta) override;
	void draw(sf::RenderTarget& target) override;

private:
	sf::Texture m_texture;
	VirtualScreen m_screen;
	GameResult m_result;
	sf::Time m_age = sf::Time::Zero; // keys are ignored for a moment so a held key can't skip the screen
};
