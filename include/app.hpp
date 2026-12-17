#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "bitmap_font.hpp"
#include "difficulty.hpp"
#include "game_result.hpp"
#include "object_set.hpp"
#include "state.hpp"
#include "tileset_bundle.hpp"

// Absolute path injected by CMake; falls back to the old relative path.
#ifndef PSB_ASSET_DIR
#define PSB_ASSET_DIR "../assets/"
#endif

inline std::string assetPath(const std::string& relative) {
	return std::string(PSB_ASSET_DIR) + relative;
}

enum class StateId { Splash, MainMenu, Game, LevelEditor, GameOver };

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

	// The object pictures and what each kind can do (sprites/objects.png and objects.def).
	ObjectSet& objectSet() { return m_objectSet; }

	// TrueType font for text that needs lower case and punctuation (editor status bar).
	sf::Font& uiFont() { return m_uiFont; }
	bool hasUiFont() const { return m_hasUiFont; }

	// A tileset sheet plus its tile flags, loaded on first use and cached.
	// Returns nullptr if the image can't be loaded.
	TilesetBundle* tilesetBundle(const std::string& file);
	// Sheets the editor can use: PNGs in assets/tileset with a .props file next to them.
	std::vector<std::string> tilesetFiles() const;

	// Level selection lives here, so it survives state changes.
	bool hasLevels() const { return !m_levels.empty(); }
	void cycleLevel(int step);
	std::string selectedLevelName() const;
	std::string selectedLevelPath() const;

	Difficulty difficulty() const { return m_difficulty; }
	void cycleDifficulty(int step);

	// How the last game ended: written by Game, read by the end screen.
	const GameResult& result() const { return m_result; }
	void setResult(GameResult result) { m_result = std::move(result); }

private:
	struct LevelInfo {
		std::string file; // file name without extension (sort key)
		std::string name; // display name: the level's "name" line, or the file name
		std::string path;
	};

	bool loadUiFont();
	void toggleFullscreen();
	void resetView();
	void scanLevels();
	void applyPendingState();

	sf::RenderWindow m_window;
	BitmapFont m_font;
	ObjectSet m_objectSet; // loaded once at startup
	sf::Font m_uiFont;
	bool m_hasUiFont = false;
	bool m_fullscreen = false;
	std::map<std::string, std::unique_ptr<TilesetBundle>> m_bundles;
	std::vector<LevelInfo> m_levels;
	int m_selectedLevel = 0;
	Difficulty m_difficulty = Difficulty::Medium;
	GameResult m_result;

	// Declared last so the current state is destroyed first.
	std::unique_ptr<State> m_state;
	std::optional<StateId> m_pending;
};
