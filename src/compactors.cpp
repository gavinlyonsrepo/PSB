#include "compactors.hpp"

sf::Vector2i Compactors::cell(const Instance& c, int index) {
	return sf::Vector2i(c.anchor.x + (index % 2), c.anchor.y + (index / 2));
}

void Compactors::build(const Level& level, const TileProperties& props, const CompactorStyle& style) {
	m_compactors.clear();
	m_style = style.empty() ? nullptr : &style;
	if (!m_style) return;

	// look for the four "open" tiles in their 2x2 arrangement anywhere in the level
	for (const CompactorDef& def : m_style->defs()) {
		for (int y = 0; y + 1 < level.height(); ++y) {
			for (int x = 0; x + 1 < level.width(); ++x) {
				if (level.tile(x, y) != def.open[0] || level.tile(x + 1, y) != def.open[1] ||
				    level.tile(x, y + 1) != def.open[2] || level.tile(x + 1, y + 1) != def.open[3])
					continue;

				Instance c;
				c.def = &def;
				c.anchor = sf::Vector2i(x, y);
				for (int i = 0; i < 4; ++i)
					c.floor[i] = props.has(def.open[static_cast<std::size_t>(i)], TileProperties::Hazard);
				m_compactors.push_back(c);
			}
		}
	}
}

void Compactors::show(const Instance& c, const std::array<int, 4>& tiles, const Context& context, Result& result) {
	for (int i = 0; i < 4; ++i) {
		const sf::Vector2i at = cell(c, i);
		context.level.setTile(at.x, at.y, tiles[static_cast<std::size_t>(i)]);
		context.tileMap.setTile(at.x, at.y, tiles[static_cast<std::size_t>(i)]);
	}
	result.tilesChanged = true;
}

Compactors::Result Compactors::update(sf::Time delta, const Context& context) {
	Result result;
	if (!m_style) return result;

	for (Instance& c : m_compactors) {
		switch (c.state) {
			case State::Open: {
				// whatever has arrived on a floor tile is destroyed, and the compactor closes on it
				bool prey = false;
				for (int i = 0; i < 4; ++i) {
					if (!c.floor[i]) continue;
					const sf::Vector2i at = cell(c, i);

					if (context.playerArrived && context.playerTile == at) {
						result.playerCrushed = true;
						prey = true;
					}
					if (context.robots.crushAt(at)) prey = true;
					if (context.objects.crushAt(at)) prey = true;
				}
				if (prey) {
					c.state = State::Closing;
					show(c, c.def->middle, context, result);
					c.timer = m_style->step();
				}
				break;
			}

			case State::Closing:
				c.timer -= delta;
				if (c.timer <= sf::Time::Zero) {
					c.state = State::Closed;
					show(c, c.def->closed, context, result);
					c.timer = m_style->closedTime();
				}
				break;

			case State::Closed:
				c.timer -= delta;
				if (c.timer <= sf::Time::Zero) {
					c.state = State::Opening;
					show(c, c.def->middle, context, result);
					c.timer = m_style->step();
				}
				break;

			case State::Opening:
				c.timer -= delta;
				if (c.timer <= sf::Time::Zero) {
					c.state = State::Open;
					show(c, c.def->open, context, result);
				}
				break;
		}
	}
	return result;
}

bool Compactors::blocks(int x, int y) const {
	const sf::Vector2i p(x, y);
	for (const Instance& c : m_compactors) {
		if (c.state == State::Open) continue;
		for (int i = 0; i < 4; ++i)
			if (c.floor[i] && cell(c, i) == p) return true;
	}
	return false;
}
