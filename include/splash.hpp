#pragma once

#include <SFML/Graphics.hpp>

#include "state.hpp"

// Intro screen: shows assets/images/intro.jpg scaled to fit the window
// (aspect ratio kept, black bars if the shapes differ).
// Space, Enter or Escape continues to the main menu.
class Splash : public State {
public:
	explicit Splash(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time) override {}
	void draw(sf::RenderTarget& target) override;

private:
	sf::Texture m_texture; // declared before the sprite that points at it
	sf::Sprite m_sprite;
};
