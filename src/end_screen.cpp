#include "end_screen.hpp"

#include <cstdio>
#include <iostream>
#include <string>

#include "app.hpp"

namespace {

const sf::Vector2u kScreenSize(320, 200);

// Measured from gameover.png: the five labels end with their colon at x=175,
// on text rows starting at y=55 and 16 px apart.
constexpr float kValueX = 184.f;
constexpr float kFirstRowY = 55.f;
constexpr float kRowStep = 16.f;
constexpr std::size_t kMaxValueChars = 16; // (312 - 184) / 8: longer names would run off the screen

constexpr float kHeadlineY = 30.f; // free band between the title banner and the first label
constexpr float kHeadlineScale = 2.f;

const sf::Color kWinColor(162, 227, 0);
const sf::Color kLoseColor(227, 32, 0);
const sf::Color kValueColor(238, 221, 119);

std::string clockText(int totalSeconds) {
	char buf[32];
	std::snprintf(buf, sizeof buf, "%02d:%02d:%02d", totalSeconds / 3600, (totalSeconds / 60) % 60, totalSeconds % 60);
	return buf;
}

std::string threeDigits(int value) {
	char buf[16];
	std::snprintf(buf, sizeof buf, "%03d", value < 0 ? 0 : (value > 999 ? 999 : value));
	return buf;
}

} // namespace

EndScreen::EndScreen(App& app)
	: State(app), m_screen(kScreenSize), m_result(app.result()) {

	const std::string path = assetPath("images/gameover.png");
	if (!m_texture.loadFromFile(path)) {
		std::cerr << "Failed to load " << path << "\n";
		m_app.changeState(StateId::MainMenu);
		return;
	}
	m_texture.setSmooth(false);
	m_screen.resize(m_app.window().getSize());
}

void EndScreen::handleEvent(const sf::Event& event) {
	if (event.type == sf::Event::Resized) {
		m_screen.resize(m_app.window().getSize());
		return;
	}

	// KeyReleased: if a key was still held when the game ended, its repeat must not skip this screen
	if (event.type != sf::Event::KeyReleased || m_age < sf::seconds(0.5f)) return;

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

void EndScreen::update(sf::Time delta) {
	m_age += delta;
}

void EndScreen::draw(sf::RenderTarget& target) {
	target.setView(m_screen.view());

	sf::Sprite background(m_texture);
	target.draw(background);

	BitmapFont& font = m_app.font();

	// "YOU WIN!" / "YOU LOSE!" centred at the top
	const std::string headline = m_result.won ? "YOU WIN!" : "YOU LOSE!";
	const float headlineWidth = static_cast<float>(headline.size()) * 8.f * kHeadlineScale;
	font.draw(target, headline, sf::Vector2f((320.f - headlineWidth) / 2.f, kHeadlineY),
	          m_result.won ? kWinColor : kLoseColor, kHeadlineScale);

	// the five values, one per label of the picture
	const std::string values[5] = {
		m_result.scenario.substr(0, kMaxValueChars),
		clockText(m_result.elapsedSeconds),
		threeDigits(m_result.robotsRemaining),
		threeDigits(m_result.secretsRemaining),
		toString(m_result.difficulty),
	};
	for (int i = 0; i < 5; ++i)
		font.draw(target, values[i], sf::Vector2f(kValueX, kFirstRowY + kRowStep * static_cast<float>(i)), kValueColor);
}
