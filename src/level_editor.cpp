#include "level_editor.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>

#include "app.hpp"

// Tile numbers on the map and palette use the pixel bitmap font (it stays crisp when the
// view is zoomed). The status bar uses the TrueType UI font, so it can use normal text.

namespace {

constexpr int kPaletteW = 320;          // right panel, pixels
constexpr int kStatusH = 160;           // bottom bar, pixels
constexpr int kPaletteCols = 6;
constexpr float kPalettePad = 4.f;      // palette units
constexpr float kPaletteZoom = 2.f;
constexpr std::size_t kMaxNameLength = 32;
constexpr float kStatusSeconds = 4.f;

const sf::Color kBright(90, 255, 90);
const sf::Color kDim(0, 150, 0);
const sf::Color kGrey(150, 150, 150);
const sf::Color kYellow(255, 230, 80);

constexpr TileProperties::Flag kFlags[TileProperties::kFlagCount] = {
	TileProperties::Solid, TileProperties::Hazard, TileProperties::Movable,
	TileProperties::Searchable, TileProperties::Special};

const sf::Color kFlagColors[TileProperties::kFlagCount] = {
	sf::Color(230, 50, 50),  // solid
	sf::Color(255, 150, 0),  // hazard
	sf::Color(240, 220, 0),  // movable
	sf::Color(60, 220, 60),  // searchable
	sf::Color(90, 150, 255), // special
};

void addQuad(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f size, sf::Color color) {
	va.append(sf::Vertex(pos, color));
	va.append(sf::Vertex(sf::Vector2f(pos.x + size.x, pos.y), color));
	va.append(sf::Vertex(sf::Vector2f(pos.x + size.x, pos.y + size.y), color));
	va.append(sf::Vertex(sf::Vector2f(pos.x, pos.y + size.y), color));
}

// One coloured dot per flag, each flag in its own fixed slot along the bottom edge.
void addDots(sf::VertexArray& dots, std::uint8_t flags, sf::Vector2f origin, float tile) {
	for (int i = 0; i < TileProperties::kFlagCount; ++i) {
		if (flags & kFlags[i]) {
			addQuad(dots, sf::Vector2f(origin.x + 2.f + 4.f * static_cast<float>(i), origin.y + tile - 4.f),
			        sf::Vector2f(3.f, 3.f), kFlagColors[i]);
		}
	}
}

void drawOutline(sf::RenderTarget& target, sf::Vector2f pos, float size, sf::Color color, float inset) {
	sf::RectangleShape r(sf::Vector2f(size - 2.f * inset - 2.f, size - 2.f * inset - 2.f));
	r.setPosition(pos.x + inset + 1.f, pos.y + inset + 1.f);
	r.setFillColor(sf::Color::Transparent);
	r.setOutlineColor(color);
	r.setOutlineThickness(1.f);
	target.draw(r);
}

std::string hexOf(int id) {
	char buf[16];
	std::snprintf(buf, sizeof buf, "%02X", id);
	return buf;
}

char letterOf(RobotType type) {
	switch (type) {
		case RobotType::Hover:  return 'H';
		case RobotType::Roller: return 'R';
		case RobotType::Evil:   return 'E';
	}
	return '?';
}

char letterOf(SecretType type) {
	switch (type) {
		case SecretType::Emp:    return 'E';
		case SecretType::Magnet: return 'M';
		case SecretType::Medkit: return 'K';
		case SecretType::Bomb:   return 'B';
		case SecretType::Ammo:   return 'A';
	}
	return '?';
}

// Status bar text: the TrueType UI font when available (lower case, punctuation),
// else the bitmap font as a last resort.
constexpr unsigned kBigText = 22;
constexpr unsigned kHelpText = 17;
constexpr unsigned kSmallText = 15;

void drawText(sf::RenderTarget& target, App& app, const std::string& text, sf::Vector2f pos,
              unsigned size, sf::Color color) {
	if (app.hasUiFont()) {
		sf::Text t(text, app.uiFont(), size);
		t.setFillColor(color);
		t.setPosition(pos);
		target.draw(t);
	} else {
		app.font().draw(target, text, pos, color, 2.f);
	}
}

const char* patrolWords(Patrol patrol) {
	return patrol == Patrol::NorthSouth ? "north-south" : "west-east";
}

} // namespace

// ------------------------------------------------------------------ setup

LevelEditor::LevelEditor(App& app)
	: State(app), m_levelPath(app.selectedLevelPath()) {

	if (std::filesystem::exists(m_levelPath)) {
		if (!m_level.load(m_levelPath)) {
			// Don't fall back to a blank level: saving would overwrite the broken file.
			std::cerr << "Editor not opened: fix " << m_levelPath << " first\n";
			m_app.changeState(StateId::MainMenu);
			return;
		}
	} else {
		m_level = Level::blank(10, 10, 9);
	}

	m_sheets = m_app.tilesetFiles();

	if (!useTileset(m_level.tilesetFile())) {
		std::cerr << "Cannot load tileset " << m_level.tilesetFile() << "\n";
		m_app.changeState(StateId::MainMenu);
		return;
	}

	// start with both panels scrolled to the top-left
	m_mapView.setCenter(m_mapView.getSize() / 2.f);
	m_paletteView.setCenter(m_paletteView.getSize() / 2.f);
	clampMapView();
	clampPaletteView();

	if (m_level.maxTileId() >= m_bundle->tileset.tileCount())
		setStatus("This level uses tiles that the sheet does not have.");
}

LevelEditor::Layout LevelEditor::layout() const {
	const sf::Vector2u w = m_app.window().getSize();
	const int width = static_cast<int>(w.x);
	const int height = static_cast<int>(w.y);

	Layout l;
	// max(): a tiny window must not produce negative sizes
	const int panelH = std::max(1, height - kStatusH);
	l.map = sf::IntRect(0, 0, std::max(1, width - kPaletteW), panelH);
	l.palette = sf::IntRect(std::max(0, width - kPaletteW), 0, kPaletteW, panelH);
	l.status = sf::IntRect(0, panelH, width, kStatusH);
	return l;
}

bool LevelEditor::useTileset(const std::string& file) {
	TilesetBundle* bundle = m_app.tilesetBundle(file);
	if (!bundle) return false;

	m_bundle = bundle;
	m_level.setTilesetFile(file);
	m_tileSize = static_cast<int>(bundle->tileset.tileSize().x);
	m_selectedTile = std::clamp(m_selectedTile, 0, bundle->tileset.tileCount() - 1);

	m_tileMap.build(bundle->tileset, m_level);
	rebuildPalette();
	updateViews();
	return true;
}

sf::Vector2f LevelEditor::paletteOrigin(int id) const {
	const float ts = static_cast<float>(m_tileSize);
	return sf::Vector2f(kPalettePad + static_cast<float>(id % kPaletteCols) * ts,
	                    kPalettePad + static_cast<float>(id / kPaletteCols) * ts);
}

void LevelEditor::rebuildPalette() {
	const Tileset& tileset = m_bundle->tileset;
	const float ts = static_cast<float>(m_tileSize);

	m_paletteVerts.clear();
	m_paletteVerts.setPrimitiveType(sf::Quads);

	for (int id = 0; id < tileset.tileCount(); ++id) {
		const sf::Vector2f o = paletteOrigin(id);
		const sf::IntRect r = tileset.rect(id);
		const float tu = static_cast<float>(r.left);
		const float tv = static_cast<float>(r.top);
		const float tw = static_cast<float>(r.width);
		const float th = static_cast<float>(r.height);

		m_paletteVerts.append(sf::Vertex(o, sf::Vector2f(tu, tv)));
		m_paletteVerts.append(sf::Vertex(sf::Vector2f(o.x + ts, o.y), sf::Vector2f(tu + tw, tv)));
		m_paletteVerts.append(sf::Vertex(sf::Vector2f(o.x + ts, o.y + ts), sf::Vector2f(tu + tw, tv + th)));
		m_paletteVerts.append(sf::Vertex(sf::Vector2f(o.x, o.y + ts), sf::Vector2f(tu, tv + th)));
	}
}

void LevelEditor::updateViews() {
	const Layout l = layout();
	const sf::Vector2u win = m_app.window().getSize();

	auto viewport = [&](const sf::IntRect& r) {
		return sf::FloatRect(static_cast<float>(r.left) / static_cast<float>(win.x),
		                     static_cast<float>(r.top) / static_cast<float>(win.y),
		                     static_cast<float>(r.width) / static_cast<float>(win.x),
		                     static_cast<float>(r.height) / static_cast<float>(win.y));
	};

	m_mapView.setViewport(viewport(l.map));
	m_mapView.setSize(static_cast<float>(l.map.width) / static_cast<float>(m_zoom),
	                  static_cast<float>(l.map.height) / static_cast<float>(m_zoom));

	m_paletteView.setViewport(viewport(l.palette));
	m_paletteView.setSize(static_cast<float>(l.palette.width) / kPaletteZoom,
	                      static_cast<float>(l.palette.height) / kPaletteZoom);

	clampMapView();
	clampPaletteView();
}

void LevelEditor::clampMapView() {
	const sf::Vector2f half = m_mapView.getSize() / 2.f;
	const float worldW = static_cast<float>(m_level.width() * m_tileSize);
	const float worldH = static_cast<float>(m_level.height() * m_tileSize);

	sf::Vector2f c = m_mapView.getCenter();
	c.x = std::clamp(c.x, half.x, std::max(half.x, worldW - half.x));
	c.y = std::clamp(c.y, half.y, std::max(half.y, worldH - half.y));
	m_mapView.setCenter(c);
}

void LevelEditor::clampPaletteView() {
	const sf::Vector2f half = m_paletteView.getSize() / 2.f;
	const int rows = (m_bundle->tileset.tileCount() + kPaletteCols - 1) / kPaletteCols;
	const float contentH = 2.f * kPalettePad + static_cast<float>(rows * m_tileSize);

	sf::Vector2f c = m_paletteView.getCenter();
	c.x = half.x;
	c.y = std::clamp(c.y, half.y, std::max(half.y, contentH - half.y));
	m_paletteView.setCenter(c);
}

// ------------------------------------------------------------------ input

void LevelEditor::handleEvent(const sf::Event& event) {
	if (event.type == sf::Event::Resized) { // window resized or fullscreen toggled
		updateViews();
		return;
	}

	if (m_editingName) {
		handleNameEvent(event);
		return;
	}

	switch (event.type) {
		case sf::Event::KeyPressed:
			handleKey(event.key);
			break;
		case sf::Event::MouseButtonPressed:
			handleMouseButton(event.mouseButton);
			break;
		case sf::Event::MouseButtonReleased:
			if (event.mouseButton.button == sf::Mouse::Left) m_dragging = false;
			break;
		case sf::Event::MouseMoved:
			handleMouseMove(event.mouseMove);
			break;
		case sf::Event::MouseWheelScrolled:
			handleWheel(event.mouseWheelScroll);
			break;
		default:
			break;
	}
}

void LevelEditor::handleNameEvent(const sf::Event& event) {
	if (event.type == sf::Event::TextEntered) {
		const sf::Uint32 c = event.text.unicode;
		const bool allowed = c < 128 && (std::isalnum(static_cast<int>(c)) || c == ' ' || c == '.' || c == ':');
		if (allowed && m_nameBuffer.size() < kMaxNameLength)
			m_nameBuffer.push_back(static_cast<char>(c));
		return;
	}

	if (event.type != sf::Event::KeyPressed) return;

	switch (event.key.code) {
		case sf::Keyboard::BackSpace:
			if (!m_nameBuffer.empty()) m_nameBuffer.pop_back();
			break;
		case sf::Keyboard::Enter:
			while (!m_nameBuffer.empty() && m_nameBuffer.back() == ' ') m_nameBuffer.pop_back();
			m_level.setName(m_nameBuffer);
			m_dirty = true;
			m_editingName = false;
			break;
		case sf::Keyboard::Escape:
			m_editingName = false;
			break;
		default:
			break;
	}
}

void LevelEditor::handleKey(const sf::Event::KeyEvent& key) {
	if (key.code != sf::Keyboard::Escape) m_discardArmed = false;

	const float scroll = static_cast<float>(m_tileSize) * 2.f;

	switch (key.code) {
		case sf::Keyboard::Escape: onEscape(); break;
		case sf::Keyboard::Enter:  save(); break;
		case sf::Keyboard::F2:
			m_editingName = true;
			m_nameBuffer = m_level.name();
			break;

		case sf::Keyboard::T: m_tool = Tool::Tile; break;
		case sf::Keyboard::P: m_tool = Tool::Player; break;
		case sf::Keyboard::R: m_tool = Tool::Robot; break;
		case sf::Keyboard::X: m_tool = Tool::Secret; break;
		case sf::Keyboard::F: m_tool = Tool::Flags; break;

		case sf::Keyboard::N:
			m_numbers = static_cast<NumberMode>((static_cast<int>(m_numbers) + 1) % 3);
			break;
		case sf::Keyboard::V: m_showFlags = !m_showFlags; break;
		case sf::Keyboard::Z:
			m_zoom = m_zoom % 3 + 1;
			updateViews();
			break;
		case sf::Keyboard::L: nextSheet(); break;
		case sf::Keyboard::I: printLists(); break;
		case sf::Keyboard::O:
			m_patrol = (m_patrol == Patrol::NorthSouth) ? Patrol::WestEast : Patrol::NorthSouth;
			break;

		case sf::Keyboard::Up:    m_mapView.move(0.f, -scroll); clampMapView(); break;
		case sf::Keyboard::Down:  m_mapView.move(0.f, scroll);  clampMapView(); break;
		case sf::Keyboard::Left:  m_mapView.move(-scroll, 0.f); clampMapView(); break;
		case sf::Keyboard::Right: m_mapView.move(scroll, 0.f);  clampMapView(); break;

		case sf::Keyboard::Num1: case sf::Keyboard::Numpad1: numberKey(1); break;
		case sf::Keyboard::Num2: case sf::Keyboard::Numpad2: numberKey(2); break;
		case sf::Keyboard::Num3: case sf::Keyboard::Numpad3: numberKey(3); break;
		case sf::Keyboard::Num4: case sf::Keyboard::Numpad4: numberKey(4); break;
		case sf::Keyboard::Num5: case sf::Keyboard::Numpad5: numberKey(5); break;

		default: break;
	}
}

void LevelEditor::numberKey(int n) {
	switch (m_tool) {
		case Tool::Robot:
			if (n <= kRobotTypeCount) m_robotType = static_cast<RobotType>(n - 1);
			break;
		case Tool::Secret:
			if (n <= kSecretTypeCount) m_secretType = static_cast<SecretType>(n - 1);
			break;
		case Tool::Flags:
			if (n <= TileProperties::kFlagCount) {
				m_bundle->props.toggle(m_selectedTile, kFlags[n - 1]);
				m_propsDirty = true;
			}
			break;
		default:
			break;
	}
}

void LevelEditor::handleMouseButton(const sf::Event::MouseButtonEvent& e) {
	if (e.button != sf::Mouse::Left && e.button != sf::Mouse::Right) return;

	const sf::Vector2i pixel(e.x, e.y);
	const bool right = (e.button == sf::Mouse::Right);

	if (layout().palette.contains(pixel)) {
		const int id = paletteTileAt(pixel);
		if (!right && id >= 0) {
			m_selectedTile = id;
			// choosing a tile means you want to paint it, unless you are marking flags
			if (m_tool != Tool::Flags) m_tool = Tool::Tile;
		}
		return;
	}

	sf::Vector2i square;
	if (squareAt(pixel, square)) {
		if (!right && m_tool == Tool::Tile) m_dragging = true;
		applyTool(square, right);
	}
}

void LevelEditor::handleMouseMove(const sf::Event::MouseMoveEvent& e) {
	if (!m_dragging || m_tool != Tool::Tile) return;

	sf::Vector2i square;
	if (squareAt(sf::Vector2i(e.x, e.y), square))
		paint(square);
}

void LevelEditor::handleWheel(const sf::Event::MouseWheelScrollEvent& e) {
	const Layout l = layout();
	const sf::Vector2i pixel(e.x, e.y);
	const float step = static_cast<float>(m_tileSize) * 3.f;

	if (l.palette.contains(pixel)) {
		m_paletteView.move(0.f, -e.delta * step);
		clampPaletteView();
	} else if (l.map.contains(pixel)) {
		const bool sideways = e.wheel == sf::Mouse::HorizontalWheel ||
		                      sf::Keyboard::isKeyPressed(sf::Keyboard::LShift) ||
		                      sf::Keyboard::isKeyPressed(sf::Keyboard::RShift);
		if (sideways) m_mapView.move(-e.delta * step, 0.f);
		else          m_mapView.move(0.f, -e.delta * step);
		clampMapView();
	}
}

void LevelEditor::applyTool(sf::Vector2i square, bool rightClick) {
	const int tile = m_level.tile(square.x, square.y);

	switch (m_tool) {
		case Tool::Tile:
			if (rightClick) m_selectedTile = tile; // eyedropper
			else paint(square);
			break;

		case Tool::Flags:
			if (!rightClick) m_selectedTile = tile; // pick the tile whose flags you want to edit
			break;

		case Tool::Player:
			if (rightClick) break;
			m_level.setPlayerStart(square);
			m_dirty = true;
			if (m_level.isSolid(square.x, square.y, m_bundle->props))
				setStatus("Warning: the player start is on a solid tile.");
			break;

		case Tool::Robot:
			if (rightClick) {
				if (m_level.removeRobotAt(square.x, square.y)) m_dirty = true;
			} else if (m_bundle->props.has(tile, TileProperties::Solid)) {
				setStatus("Robots cannot stand on solid tiles.");
			} else {
				m_level.setRobot({m_robotType, m_patrol, square});
				m_dirty = true;
			}
			break;

		case Tool::Secret:
			if (rightClick) {
				if (m_level.removeSecretAt(square.x, square.y)) m_dirty = true;
			} else if (!m_bundle->props.has(tile, TileProperties::Searchable)) {
				setStatus("Not searchable. Mark this tile searchable with the Flags tool (F).");
			} else {
				m_level.setSecret({m_secretType, square});
				m_dirty = true;
			}
			break;
	}
}

void LevelEditor::paint(sf::Vector2i square) {
	if (m_level.tile(square.x, square.y) == m_selectedTile) return;

	m_level.setTile(square.x, square.y, m_selectedTile);
	m_tileMap.setTile(square.x, square.y, m_selectedTile);
	m_dirty = true;
}

void LevelEditor::onEscape() {
	if ((m_dirty || m_propsDirty) && !m_discardArmed) {
		m_discardArmed = true;
		setStatus("Unsaved changes. Press Esc again to leave, or Enter to save.");
		return;
	}
	m_app.changeState(StateId::MainMenu);
}

void LevelEditor::save() {
	const bool savedFlags = m_propsDirty;

	const bool levelOk = m_level.save(m_levelPath);
	bool propsOk = true;
	if (m_propsDirty) propsOk = m_bundle->props.save(m_bundle->propsPath);

	if (levelOk) m_dirty = false;
	if (propsOk) m_propsDirty = false;

	if (levelOk && propsOk)
		setStatus(savedFlags ? "Saved level and tile flags." : "Saved level.");
	else
		setStatus("Save failed, see the console.");
}

void LevelEditor::nextSheet() {
	if (m_sheets.size() < 2) {
		setStatus("No other sheets. A sheet needs a .props file next to its .png.");
		return;
	}

	const auto it = std::find(m_sheets.begin(), m_sheets.end(), m_bundle->file);
	const std::size_t next = (it == m_sheets.end())
		? 0
		: (static_cast<std::size_t>(it - m_sheets.begin()) + 1) % m_sheets.size();

	if (!useTileset(m_sheets[next])) {
		setStatus("Could not load that sheet.");
		return;
	}

	m_dirty = true;
	if (m_level.maxTileId() >= m_bundle->tileset.tileCount())
		setStatus("This level uses tiles that the sheet does not have.");
	else
		setStatus("Now using " + m_sheets[next] + ".");
}

void LevelEditor::printLists() const {
	std::cout << "Level: " << (m_level.name().empty() ? "(unnamed)" : m_level.name())
	          << " (" << m_level.width() << "x" << m_level.height() << ", sheet "
	          << m_level.tilesetFile() << ")\n";
	std::cout << "  player start " << m_level.playerStart().x << "," << m_level.playerStart().y << "\n";
	for (const Robot& r : m_level.robots())
		std::cout << "  robot " << toString(r.type) << " at " << r.pos.x << "," << r.pos.y
		          << " patrol " << toString(r.patrol) << "\n";
	for (const Secret& s : m_level.secrets())
		std::cout << "  secret " << toString(s.type) << " at " << s.pos.x << "," << s.pos.y << "\n";
}

void LevelEditor::setStatus(const std::string& text) {
	m_status = text;
	m_statusClock.restart();
}

// ------------------------------------------------------------------ picking

bool LevelEditor::squareAt(sf::Vector2i pixel, sf::Vector2i& square) const {
	if (!layout().map.contains(pixel)) return false;

	const sf::Vector2f p = m_app.window().mapPixelToCoords(pixel, m_mapView);
	const float ts = static_cast<float>(m_tileSize);
	square = sf::Vector2i(static_cast<int>(std::floor(p.x / ts)), static_cast<int>(std::floor(p.y / ts)));
	return m_level.inBounds(square.x, square.y);
}

int LevelEditor::paletteTileAt(sf::Vector2i pixel) const {
	if (!layout().palette.contains(pixel)) return -1;

	const sf::Vector2f p = m_app.window().mapPixelToCoords(pixel, m_paletteView);
	const float ts = static_cast<float>(m_tileSize);
	const int col = static_cast<int>(std::floor((p.x - kPalettePad) / ts));
	const int row = static_cast<int>(std::floor((p.y - kPalettePad) / ts));
	if (col < 0 || col >= kPaletteCols || row < 0) return -1;

	const int id = row * kPaletteCols + col;
	return id < m_bundle->tileset.tileCount() ? id : -1;
}

// ------------------------------------------------------------------ text

const char* LevelEditor::toolName() const {
	switch (m_tool) {
		case Tool::Tile:   return "Tile";
		case Tool::Player: return "Player";
		case Tool::Robot:  return "Robot";
		case Tool::Secret: return "Secret";
		case Tool::Flags:  return "Flags";
	}
	return "?";
}

std::string LevelEditor::numberLabel(int id) const {
	switch (m_numbers) {
		case NumberMode::Hex:     return hexOf(id);
		case NumberMode::Decimal: return std::to_string(id);
		case NumberMode::Off:     break;
	}
	return {};
}

std::string LevelEditor::flagWords(int id) const {
	std::string words;
	for (const TileProperties::Flag flag : kFlags) {
		if (!m_bundle->props.has(id, flag)) continue;
		if (!words.empty()) words += ' ';
		words += TileProperties::name(flag);
	}
	return words;
}

std::string LevelEditor::hoverText() const {
	sf::Vector2i sq;
	if (!squareAt(sf::Mouse::getPosition(m_app.window()), sq)) return {};

	std::string text = "Square " + std::to_string(sq.x) + ", " + std::to_string(sq.y) +
	                   "     Tile " + std::to_string(m_level.tile(sq.x, sq.y));

	if (m_level.playerStart() == sq) text += "     Player start";
	if (const Robot* r = m_level.robotAt(sq.x, sq.y)) {
		text += std::string("     Robot: ") + toString(r->type);
		if (r->type != RobotType::Evil) text += std::string(", ") + patrolWords(r->patrol);
	}
	if (const Secret* s = m_level.secretAt(sq.x, sq.y))
		text += std::string("     Secret: ") + toString(s->type);
	return text;
}

// ------------------------------------------------------------------ drawing

void LevelEditor::draw(sf::RenderTarget& target) {
	target.setView(m_mapView);
	drawMap(target);

	target.setView(m_paletteView);
	drawPalette(target);

	// status bar: one view unit = one pixel, whatever the window size
	const sf::Vector2u size = target.getSize();
	target.setView(sf::View(sf::FloatRect(0.f, 0.f, static_cast<float>(size.x), static_cast<float>(size.y))));
	drawStatus(target);
}

void LevelEditor::decorate(sf::RenderTarget& target, sf::VertexArray& dots, int id, sf::Vector2f origin) {
	const std::string label = numberLabel(id);
	if (!label.empty())
		m_app.font().draw(target, label, origin + sf::Vector2f(2.f, 2.f), sf::Color::Green);

	if (m_showFlags || m_tool == Tool::Flags)
		addDots(dots, m_bundle->props.flags(id), origin, static_cast<float>(m_tileSize));
}

void LevelEditor::drawMap(sf::RenderTarget& target) {
	target.draw(m_tileMap);

	const float ts = static_cast<float>(m_tileSize);
	const sf::Vector2f c = m_mapView.getCenter();
	const sf::Vector2f half = m_mapView.getSize() / 2.f;

	// only decorate the squares currently in view
	const int x0 = std::max(0, static_cast<int>((c.x - half.x) / ts));
	const int y0 = std::max(0, static_cast<int>((c.y - half.y) / ts));
	const int x1 = std::min(m_level.width() - 1, static_cast<int>((c.x + half.x) / ts));
	const int y1 = std::min(m_level.height() - 1, static_cast<int>((c.y + half.y) / ts));

	sf::VertexArray dots(sf::Quads);
	for (int y = y0; y <= y1; ++y)
		for (int x = x0; x <= x1; ++x)
			decorate(target, dots, m_level.tile(x, y),
			         sf::Vector2f(static_cast<float>(x) * ts, static_cast<float>(y) * ts));
	target.draw(dots);

	drawMarkers(target);

	sf::Vector2i hover;
	if (squareAt(sf::Mouse::getPosition(m_app.window()), hover))
		drawOutline(target, sf::Vector2f(static_cast<float>(hover.x) * ts, static_cast<float>(hover.y) * ts),
		            ts, kYellow, 0.f);
}

// Player = cyan P (left), robot = red letter (centre) with its patrol line, secret = magenta letter (right)
void LevelEditor::drawMarkers(sf::RenderTarget& target) {
	const float ts = static_cast<float>(m_tileSize);
	const float letterY = ts - 14.f;
	BitmapFont& font = m_app.font();

	for (const Robot& r : m_level.robots()) {
		const sf::Vector2f o(static_cast<float>(r.pos.x) * ts, static_cast<float>(r.pos.y) * ts);
		drawOutline(target, o, ts, sf::Color::Red, 2.f);

		if (r.type != RobotType::Evil) {
			sf::RectangleShape line;
			if (r.patrol == Patrol::NorthSouth) {
				line.setSize(sf::Vector2f(2.f, ts - 10.f));
				line.setPosition(o.x + ts / 2.f - 1.f, o.y + 5.f);
			} else {
				line.setSize(sf::Vector2f(ts - 10.f, 2.f));
				line.setPosition(o.x + 5.f, o.y + ts / 2.f - 1.f);
			}
			line.setFillColor(sf::Color::Red);
			target.draw(line);
		}
		font.draw(target, std::string(1, letterOf(r.type)), o + sf::Vector2f(ts / 2.f - 4.f, letterY), sf::Color::Red);
	}

	for (const Secret& s : m_level.secrets()) {
		const sf::Vector2f o(static_cast<float>(s.pos.x) * ts, static_cast<float>(s.pos.y) * ts);
		drawOutline(target, o, ts, sf::Color::Magenta, 5.f);
		font.draw(target, std::string(1, letterOf(s.type)), o + sf::Vector2f(ts - 10.f, letterY), sf::Color::Magenta);
	}

	const sf::Vector2f p(static_cast<float>(m_level.playerStart().x) * ts,
	                     static_cast<float>(m_level.playerStart().y) * ts);
	drawOutline(target, p, ts, sf::Color::Cyan, 1.f);
	font.draw(target, "P", p + sf::Vector2f(2.f, letterY), sf::Color::Cyan);
}

void LevelEditor::drawPalette(sf::RenderTarget& target) {
	const sf::Vector2f c = m_paletteView.getCenter();
	const sf::Vector2f size = m_paletteView.getSize();
	const float ts = static_cast<float>(m_tileSize);

	sf::RectangleShape bg(size);
	bg.setPosition(c - size / 2.f);
	bg.setFillColor(sf::Color(25, 25, 25));
	target.draw(bg);

	sf::RenderStates states;
	states.texture = &m_bundle->tileset.texture();
	target.draw(m_paletteVerts, states);

	// numbers and flag dots for the visible rows only
	const int count = m_bundle->tileset.tileCount();
	const int r0 = std::max(0, static_cast<int>((c.y - size.y / 2.f - kPalettePad) / ts));
	const int r1 = static_cast<int>((c.y + size.y / 2.f - kPalettePad) / ts);

	sf::VertexArray dots(sf::Quads);
	for (int row = r0; row <= r1; ++row) {
		for (int col = 0; col < kPaletteCols; ++col) {
			const int id = row * kPaletteCols + col;
			if (id >= count) break;
			decorate(target, dots, id, paletteOrigin(id));
		}
	}
	target.draw(dots);

	drawOutline(target, paletteOrigin(m_selectedTile), ts, kYellow, 0.f);

	const int hover = paletteTileAt(sf::Mouse::getPosition(m_app.window()));
	if (hover >= 0 && hover != m_selectedTile)
		drawOutline(target, paletteOrigin(hover), ts, sf::Color::White, 0.f);
}

void LevelEditor::drawStatus(sf::RenderTarget& target) {
	const Layout l = layout();
	const float x = 10.f;
	const float top = static_cast<float>(l.status.top);

	sf::RectangleShape bg(sf::Vector2f(static_cast<float>(l.status.width), static_cast<float>(l.status.height)));
	bg.setPosition(0.f, top);
	bg.setFillColor(sf::Color(12, 12, 12));
	target.draw(bg);

	sf::RectangleShape rule(sf::Vector2f(static_cast<float>(l.status.width), 1.f));
	rule.setPosition(0.f, top);
	rule.setFillColor(kDim);
	target.draw(rule);

	sf::RectangleShape divider(sf::Vector2f(1.f, static_cast<float>(l.palette.height)));
	divider.setPosition(static_cast<float>(l.palette.left), 0.f);
	divider.setFillColor(kDim);
	target.draw(divider);

	// line 1: level info, or the name being typed
	if (m_editingName) {
		const std::string text = "Name: " + m_nameBuffer;
		drawText(target, m_app, text, sf::Vector2f(x, top + 6.f), kBigText, kYellow);

		sf::Vector2f end(x + static_cast<float>(text.size()) * 16.f, top + 6.f);
		if (m_app.hasUiFont()) {
			sf::Text measure(text, m_app.uiFont(), kBigText);
			measure.setPosition(x, top + 6.f);
			end = measure.findCharacterPos(text.size());
		}
		sf::RectangleShape caret(sf::Vector2f(2.f, 22.f));
		caret.setPosition(end.x + 1.f, end.y + 2.f);
		caret.setFillColor(kYellow);
		target.draw(caret);
	} else {
		std::string line = "Level: " + (m_level.name().empty() ? std::string("(unnamed)") : m_level.name()) +
		                   "     " + std::to_string(m_level.width()) + " x " + std::to_string(m_level.height()) +
		                   "     Robots " + std::to_string(m_level.robots().size()) +
		                   "     Secrets " + std::to_string(m_level.secrets().size()) +
		                   "     Sheet " + m_bundle->file;
		if (m_dirty || m_propsDirty) line += "     [modified]";
		drawText(target, m_app, line, sf::Vector2f(x, top + 6.f), kBigText, kBright);
	}

	// line 2: current tool and what it will place
	std::string tool = std::string("Tool: ") + toolName();
	switch (m_tool) {
		case Tool::Tile:
		case Tool::Flags: {
			tool += "     Tile " + std::to_string(m_selectedTile) + " (hex " + hexOf(m_selectedTile) + ")";
			const std::string words = flagWords(m_selectedTile);
			tool += "     Flags: " + (words.empty() ? std::string("none") : words);
			break;
		}
		case Tool::Robot:
			tool += std::string("     Type: ") + toString(m_robotType) + "     Patrol: " + patrolWords(m_patrol);
			break;
		case Tool::Secret:
			tool += std::string("     Type: ") + toString(m_secretType);
			break;
		case Tool::Player:
			tool += "     Start at " + std::to_string(m_level.playerStart().x) + ", " +
			        std::to_string(m_level.playerStart().y);
			break;
	}
	drawText(target, m_app, tool, sf::Vector2f(x, top + 32.f), kBigText, kBright);

	// line 3: a recent message, else what is under the mouse
	std::string line3;
	sf::Color line3Color = kYellow;
	if (m_editingName) {
		line3 = "Type the level name. Enter confirms, Esc cancels. Letters, digits, space, . and : only (the menu font).";
	} else if (!m_status.empty() && m_statusClock.getElapsedTime().asSeconds() < kStatusSeconds) {
		line3 = m_status;
	} else {
		line3 = hoverText();
		line3Color = kBright;
	}
	drawText(target, m_app, line3, sf::Vector2f(x, top + 58.f), kBigText, line3Color);

	// line 4: keys for the current tool
	const char* help = "";
	switch (m_tool) {
		case Tool::Tile:
			help = "Left click or drag: paint.   Right click: pick the tile under the mouse.   Click a tile in the palette to choose it.";
			break;
		case Tool::Player:
			help = "Left click: set the player start (one per level).";
			break;
		case Tool::Robot:
			help = "1 hover, 2 roller, 3 evil.   O: toggle patrol north-south / west-east.   Left click: place.   Right click: remove.";
			break;
		case Tool::Secret:
			help = "1 emp, 2 magnet, 3 medkit, 4 bomb, 5 ammo.   Left click: place on a searchable tile.   Right click: remove.";
			break;
		case Tool::Flags:
			help = "Click a tile in the palette or on the map.   1 solid, 2 hazard, 3 movable, 4 searchable, 5 special.   Enter saves the flags.";
			break;
	}
	drawText(target, m_app, help, sf::Vector2f(x, top + 88.f), kHelpText, sf::Color(130, 210, 130));

	// line 5: general keys
	drawText(target, m_app,
	         "T tile | P player | R robot | X secret | F flags | N numbers | V flag dots | Z zoom | L sheet | I list | F2 name | arrows / wheel scroll | Enter save | Esc menu",
	         sf::Vector2f(x, top + 112.f), kSmallText, sf::Color(170, 170, 170));

	// line 6: what the coloured dots on the tiles mean (one fixed slot per flag, left to right)
	float lx = x;
	const float ly = top + 136.f;
	drawText(target, m_app, "Flag dots:", sf::Vector2f(lx, ly), kSmallText, sf::Color(170, 170, 170));
	lx += 90.f;
	for (int i = 0; i < TileProperties::kFlagCount; ++i) {
		sf::RectangleShape swatch(sf::Vector2f(10.f, 10.f));
		swatch.setPosition(lx, ly + 4.f);
		swatch.setFillColor(kFlagColors[i]);
		target.draw(swatch);

		const std::string name = TileProperties::name(kFlags[i]);
		drawText(target, m_app, name, sf::Vector2f(lx + 16.f, ly), kSmallText, sf::Color(170, 170, 170));
		lx += 16.f + 9.f * static_cast<float>(name.size()) + 26.f;
	}
}
