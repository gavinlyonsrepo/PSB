#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Gameplay meaning of every tile of ONE tileset sheet. Stored in a text file
// next to the sheet (tileset.png -> tileset.props) and edited in the level
// editor, so marking tiles never needs a recompile.
//
//   # comment
//   205 solid
//   12 solid searchable shootthrough
class TileProperties {
public:
	enum Flag : std::uint8_t {
		Solid        = 1 << 0, // cannot be entered (walls, water...)
		Hazard       = 1 << 1, // whatever enters it is destroyed (the trash compactor floor)
		Searchable   = 1 << 2, // can hold a secret
		Special      = 1 << 3, // elevator, teleporter, animated... (subtypes come later)
		ShootThrough = 1 << 4, // solid, but shots and blasts pass over or through it (a window, a bed)
		Transform    = 1 << 5, // changes into another tile when a blast or similar hits it (a wooden bridge -> water)
	};
	static constexpr int kFlagCount = 6;

	// Number of tiles in the sheet; existing flags are kept.
	void resize(int tileCount) { m_flags.resize(static_cast<std::size_t>(tileCount), 0); }
	int tileCount() const { return static_cast<int>(m_flags.size()); }

	std::uint8_t flags(int id) const;
	bool has(int id, Flag flag) const { return (flags(id) & flag) != 0; }
	void toggle(int id, Flag flag);

	// load: false if the file is missing or invalid (nothing is changed then).
	// save: keeps the previous file as <path>.bak.
	bool load(const std::string& path);
	bool save(const std::string& path) const;

	static const char* name(Flag flag);
	static bool fromName(const std::string& text, Flag& out);

private:
	std::vector<std::uint8_t> m_flags;
};
