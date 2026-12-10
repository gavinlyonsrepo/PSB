#pragma once

#include <SFML/Graphics.hpp>

class App;

// One screen of the program (menu, game, editor...).
// App owns the window and the loop; a State only reacts, updates and draws.
class State {
public:
	explicit State(App& app) : m_app(app) {}
	virtual ~State() = default;

	virtual void handleEvent(const sf::Event& event) = 0;
	virtual void update(sf::Time delta) = 0;
	virtual void draw(sf::RenderTarget& target) = 0;

protected:
	App& m_app;
};
