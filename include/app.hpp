#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "bitmap_font.hpp"
#include "state.hpp"
#include "tileset.hpp"

// Absolute path injected by CMake; falls back to the old relative path.
#ifndef PSB_ASSET_DIR
#define PSB_ASSET_DIR "../assets/"
#endif

inline std::string assetPath(const std::string& relative) {
	return std::string(PSB_ASSET_DIR) + relative;
}

enum class StateId { MainMenu, Game, LevelEditor };

class App {
public:
	App();
	void run();

	// Deferred: the switch happens between frames, so a state can safely
	// request a change from inside its own handleEvent/update.
	void changeState(StateId id);
	void quit() { m_window.close(); }

	sf::RenderWindow& window() { return m_window; }
	BitmapFont& font() { return m_font; }

	// Loaded once at startup and shared by every state.
	Tileset& tileset() { return m_tileset; }
	Tileset& tilesetAlpha() { return m_tilesetAlpha; }

	// Level selection lives here, so it survives state changes.
	bool hasLevels() const { return !m_levels.empty(); }
	void cycleLevel(int step);
	std::string selectedLevelName() const;
	std::string selectedLevelPath() const;

private:
	struct LevelInfo {
		std::string name;
		std::string path;
	};

	void scanLevels();
	void applyPendingState();

	sf::RenderWindow m_window;
	BitmapFont m_font;
	Tileset m_tileset;
	Tileset m_tilesetAlpha;
	std::vector<LevelInfo> m_levels;
	int m_selectedLevel = 0;

	// Declared last so the current state is destroyed first.
	std::unique_ptr<State> m_state;
	std::optional<StateId> m_pending;
};
