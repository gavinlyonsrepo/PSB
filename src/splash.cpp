#include "splash.hpp"

#include <algorithm>
#include <iostream>

#include "app.hpp"

Splash::Splash(App& app)
	: State(app) {
	if (!m_texture.loadFromFile(assetPath("images/intro.jpg"))) {
		std::cerr << "Failed to load intro image, skipping splash\n";
		m_app.changeState(StateId::MainMenu);
		return;
	}
	m_texture.setSmooth(true); // the image is scaled down; turn this off if it is pixel art
	m_sprite.setTexture(m_texture);
}

void Splash::handleEvent(const sf::Event& event) {
	// KeyReleased, not KeyPressed: if the key is held, auto-repeat would
	// otherwise leak into the menu and activate an option.
	if (event.type != sf::Event::KeyReleased) return;

	switch (event.key.code) {
		case sf::Keyboard::Space:
		case sf::Keyboard::Enter:
		case sf::Keyboard::Escape:
			m_app.changeState(StateId::MainMenu);
			break;
		default:
			break;
	}
}

void Splash::draw(sf::RenderTarget& target) {
	const sf::Vector2f window(target.getSize());
	const sf::Vector2f image(m_texture.getSize());

	// Fit inside the window, keep the aspect ratio, centre it
	const float scale = std::min(window.x / image.x, window.y / image.y);
	m_sprite.setScale(scale, scale);
	m_sprite.setPosition((window.x - image.x * scale) / 2.f,
	                     (window.y - image.y * scale) / 2.f);

	target.draw(m_sprite);
}
