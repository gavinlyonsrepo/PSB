#include "app.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>

#include "end_screen.hpp"
#include "game.hpp"
#include "level.hpp"
#include "level_editor.hpp"
#include "main_menu.hpp"
#include "splash.hpp"

namespace {
constexpr unsigned kWindowWidth = 1280;
constexpr unsigned kWindowHeight = 800;
const char* const kWindowTitle = "The PETSCII robots strike back";
} // namespace

App::App()
	: m_window(sf::VideoMode(kWindowWidth, kWindowHeight), kWindowTitle) {
	m_window.setFramerateLimit(60); // one place, covers every state

	if (!m_font.load(assetPath("fonts/c64_font.png")))
		std::cerr << "Failed to load bitmap font\n";

	m_hasUiFont = loadUiFont();
	m_objectSet.load(); // prints why if objects.png is missing: the game then simply has no objects

	// The game can't run without its tiles: close the window so run() returns at once.
	if (!tilesetBundle(Level::kDefaultTileset)) {
		m_window.close();
		return;
	}

	scanLevels();
	changeState(StateId::Splash);
	applyPendingState();
}

void App::run() {
	sf::Clock clock;

	while (m_window.isOpen()) {
		sf::Event event;
		while (m_window.pollEvent(event)) {
			if (event.type == sf::Event::Closed) {
				m_window.close();
			} else if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::F11) {
				toggleFullscreen();
			} else {
				// after a resize SFML keeps the old coordinate system: make it match the pixels again
				if (event.type == sf::Event::Resized) resetView();
				m_state->handleEvent(event);
			}
		}

		applyPendingState();
		if (!m_window.isOpen()) break;

		m_state->update(clock.restart());
		if (!m_window.isOpen()) break;

		m_window.clear();
		m_state->draw(m_window);
		m_window.display();
	}
}

void App::resetView() {
	// One view unit = one pixel, whatever the current window size is.
	const sf::Vector2u size = m_window.getSize();
	m_window.setView(sf::View(sf::FloatRect(0.f, 0.f, static_cast<float>(size.x), static_cast<float>(size.y))));
}

// F11: fullscreen at the desktop resolution <-> the normal window.
void App::toggleFullscreen() {
	m_fullscreen = !m_fullscreen;

	if (m_fullscreen)
		m_window.create(sf::VideoMode::getDesktopMode(), kWindowTitle, sf::Style::Fullscreen);
	else
		m_window.create(sf::VideoMode(kWindowWidth, kWindowHeight), kWindowTitle, sf::Style::Default);

	m_window.setFramerateLimit(60);
	resetView();

	// states lay themselves out from the window size: tell the current one
	const sf::Vector2u size = m_window.getSize();
	sf::Event resized;
	resized.type = sf::Event::Resized;
	resized.size.width = size.x;
	resized.size.height = size.y;
	m_state->handleEvent(resized);
}

void App::changeState(StateId id) {
	m_pending = id;
}

void App::applyPendingState() {
	// Loop: a state's constructor may itself request another change
	// (e.g. Game failing to load its level goes straight back to the menu).
	while (m_pending) {
		const StateId id = *m_pending;
		m_pending.reset();
		resetView(); // editor/camera views don't leak

		switch (id) {
			case StateId::Splash:      m_state = std::make_unique<Splash>(*this);      break;
			case StateId::MainMenu:    m_state = std::make_unique<MainMenu>(*this);    break;
			case StateId::Game:        m_state = std::make_unique<Game>(*this);        break;
			case StateId::LevelEditor: m_state = std::make_unique<LevelEditor>(*this); break;
			case StateId::GameOver:    m_state = std::make_unique<EndScreen>(*this);   break;
		}
	}
}

bool App::loadUiFont() {
	// The game's own font first, then common Linux system fonts.
	const std::string candidates[] = {
		assetPath("fonts/Roboto-Regular.ttf"),
		"/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/TTF/DejaVuSansMono.ttf",
		"/usr/share/fonts/dejavu/DejaVuSansMono.ttf",
		"/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
	};
	for (const std::string& path : candidates)
		if (m_uiFont.loadFromFile(path)) return true;

	std::cerr << "No UI font found. Put a .ttf at " << candidates[0] << "\n";
	return false;
}

TilesetBundle* App::tilesetBundle(const std::string& file) {
	const auto found = m_bundles.find(file);
	if (found != m_bundles.end()) return found->second.get();

	auto bundle = std::make_unique<TilesetBundle>();
	bundle->file = file;

	const std::string imagePath = assetPath("tileset/" + file);
	if (!bundle->tileset.load(imagePath)) return nullptr;

	bundle->propsPath = std::filesystem::path(imagePath).replace_extension(".props").string();
	bundle->props.resize(bundle->tileset.tileCount());
	if (!bundle->props.load(bundle->propsPath))
		std::cerr << "No usable tile flags in " << bundle->propsPath << ", starting with none\n";

	// animated versions of some tiles: tileset.png -> tileset.anims (optional)
	const std::string animsPath = std::filesystem::path(imagePath).replace_extension(".anims").string();
	if (std::filesystem::exists(animsPath) &&
	    !bundle->animations.load(animsPath, assetPath("tileset/"), bundle->tileset.tileSize(), bundle->tileset.tileCount()))
		std::cerr << "Tile animations from " << animsPath << " ignored\n";

	// door pictures and speed: tileset.png -> tileset.doors (optional)
	const std::string doorsPath = std::filesystem::path(imagePath).replace_extension(".doors").string();
	if (std::filesystem::exists(doorsPath) && !bundle->doors.load(doorsPath, bundle->tileset.tileCount()))
		std::cerr << "Door styles from " << doorsPath << " ignored\n";

	// trash compactors: tileset.png -> tileset.compactors (optional)
	const std::string compactorsPath = std::filesystem::path(imagePath).replace_extension(".compactors").string();
	if (std::filesystem::exists(compactorsPath) &&
	    !bundle->compactors.load(compactorsPath, bundle->tileset.tileCount()))
		std::cerr << "Compactors from " << compactorsPath << " ignored\n";

	TilesetBundle* raw = bundle.get();
	m_bundles[file] = std::move(bundle);
	return raw;
}

std::vector<std::string> App::tilesetFiles() const {
	namespace fs = std::filesystem;
	std::vector<std::string> files;

	std::error_code ec;
	for (const auto& entry : fs::directory_iterator(assetPath("tileset"), ec)) {
		if (!entry.is_regular_file() || entry.path().extension() != ".png") continue;

		fs::path props = entry.path();
		props.replace_extension(".props");
		if (fs::exists(props, ec))
			files.push_back(entry.path().filename().string());
	}
	std::sort(files.begin(), files.end());
	return files;
}

void App::scanLevels() {
	namespace fs = std::filesystem;
	std::error_code ec;
	for (const auto& entry : fs::directory_iterator(assetPath("levels"), ec)) {
		if (entry.is_regular_file() && entry.path().extension() == ".txt") {
			const std::string path = entry.path().string();
			const std::string file = entry.path().stem().string();
			m_levels.push_back({file, Level::readName(path, file), path});
		}
	}
	std::sort(m_levels.begin(), m_levels.end(),
		[](const LevelInfo& a, const LevelInfo& b) { return a.file < b.file; });

	if (m_levels.empty())
		std::cerr << "No levels found in " << assetPath("levels") << "\n";
}

void App::cycleLevel(int step) {
	if (m_levels.empty()) return;
	const int n = static_cast<int>(m_levels.size());
	m_selectedLevel = (m_selectedLevel + step + n) % n;
}

std::string App::selectedLevelName() const {
	return m_levels.empty() ? std::string() : m_levels[m_selectedLevel].name;
}

std::string App::selectedLevelPath() const {
	return m_levels.empty() ? std::string() : m_levels[m_selectedLevel].path;
}

void App::cycleDifficulty(int step) {
	constexpr int n = 3;
	m_difficulty = static_cast<Difficulty>((static_cast<int>(m_difficulty) + step + n) % n);
}
