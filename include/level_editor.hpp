#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "level.hpp"
#include "state.hpp"
#include "tile_map.hpp"
#include "tile_properties.hpp"
#include "tileset_bundle.hpp"

// Level editor. Left: the level map. Right: the tileset palette.
// Bottom: status and key help. Mouse paints and picks, keys switch tools.
class LevelEditor : public State {
public:
	explicit LevelEditor(App& app);

	void handleEvent(const sf::Event& event) override;
	void update(sf::Time) override {}
	void draw(sf::RenderTarget& target) override;

private:
	enum class Tool { Tile, Player, Robot, Secret, Object, Door, Flags };
	enum class NumberMode { Off, Hex, Decimal };

	struct Layout {
		sf::IntRect map;     // pixels
		sf::IntRect palette;
		sf::IntRect status;
	};

	// setup and views
	Layout layout() const;
	bool useTileset(const std::string& file);
	void rebuildPalette();
	void updateViews();
	void clampMapView();
	void clampPaletteView();

	// input
	void handleKey(const sf::Event::KeyEvent& key);
	void handleNameEvent(const sf::Event& event);
	void handleMouseButton(const sf::Event::MouseButtonEvent& e);
	void handleMouseMove(const sf::Event::MouseMoveEvent& e);
	void handleWheel(const sf::Event::MouseWheelScrollEvent& e);
	void numberKey(int n);
	void applyTool(sf::Vector2i square, bool rightClick);
	void paint(sf::Vector2i square);
	void placeDoor(sf::Vector2i square);
	void placeObject(sf::Vector2i square);
	void onEscape();
	void save();
	void nextSheet();
	void printLists() const;
	void setStatus(const std::string& text);

	// picking
	bool squareAt(sf::Vector2i pixel, sf::Vector2i& square) const;
	int paletteTileAt(sf::Vector2i pixel) const;
	sf::Vector2f paletteOrigin(int id) const;

	// text helpers
	const char* toolName() const;
	std::string numberLabel(int id) const;
	std::string flagWords(int id) const;
	std::string hoverText() const;

	// drawing
	void drawMap(sf::RenderTarget& target);
	void drawPalette(sf::RenderTarget& target);
	void drawStatus(sf::RenderTarget& target);
	void decorate(sf::RenderTarget& target, sf::VertexArray& dots, int id, sf::Vector2f origin);
	void drawMarkers(sf::RenderTarget& target);
	void drawObjects(sf::RenderTarget& target);

	std::string m_levelPath;
	Level m_level;
	TilesetBundle* m_bundle = nullptr; // owned by App
	TileMap m_tileMap;
	sf::VertexArray m_paletteVerts{sf::Quads};
	sf::View m_mapView;
	sf::View m_paletteView;
	std::vector<std::string> m_sheets;

	int m_tileSize = 24;
	int m_zoom = 2;
	int m_selectedObject = 0; // picture of objects.png the Object tool places
	int m_selectedTile = 1;
	Tool m_tool = Tool::Tile;
	RobotType m_robotType = RobotType::Hover;
	Patrol m_patrol = Patrol::NorthSouth;
	DoorShape m_doorShape = DoorShape::Horizontal;
	DoorLock m_doorLock = DoorLock::None;
	SecretType m_secretType = SecretType::Medkit;
	NumberMode m_numbers = NumberMode::Hex;
	bool m_showFlags = true;

	bool m_dirty = false;       // level changed since last save
	bool m_propsDirty = false;  // tile flags changed since last save
	bool m_discardArmed = false;
	bool m_dragging = false;
	bool m_editingName = false;
	std::string m_nameBuffer;

	std::string m_status;
	sf::Clock m_statusClock;
};
