#include "virtual_screen.hpp"

#include <algorithm>

void VirtualScreen::resize(sf::Vector2u windowSize) {
	m_window = windowSize;

	const unsigned fitX = windowSize.x / m_size.x;
	const unsigned fitY = windowSize.y / m_size.y;
	m_scale = static_cast<int>(std::max(1u, std::min(fitX, fitY)));

	m_offset = sf::Vector2i(
		(static_cast<int>(windowSize.x) - static_cast<int>(m_size.x) * m_scale) / 2,
		(static_cast<int>(windowSize.y) - static_cast<int>(m_size.y) * m_scale) / 2);
}

sf::FloatRect VirtualScreen::viewport(const sf::IntRect& area) const {
	const float ww = static_cast<float>(std::max(1u, m_window.x));
	const float wh = static_cast<float>(std::max(1u, m_window.y));
	const float s = static_cast<float>(m_scale);

	return sf::FloatRect(
		(static_cast<float>(m_offset.x) + static_cast<float>(area.left) * s) / ww,
		(static_cast<float>(m_offset.y) + static_cast<float>(area.top) * s) / wh,
		static_cast<float>(area.width) * s / ww,
		static_cast<float>(area.height) * s / wh);
}

sf::View VirtualScreen::view() const {
	const sf::IntRect all(0, 0, static_cast<int>(m_size.x), static_cast<int>(m_size.y));

	sf::View v(sf::FloatRect(0.f, 0.f, static_cast<float>(m_size.x), static_cast<float>(m_size.y)));
	v.setViewport(viewport(all));
	return v;
}

sf::View VirtualScreen::areaView(const sf::IntRect& area, sf::Vector2f center) const {
	sf::View v(center, sf::Vector2f(static_cast<float>(area.width), static_cast<float>(area.height)));
	v.setViewport(viewport(area));
	return v;
}
