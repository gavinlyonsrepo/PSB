#pragma once

#include <string>
#include <vector>

#include "sprite_sheet.hpp"

// What kind of thing an object picture is. All objects can be moved; these are the extras.
struct ObjectType {
	std::string name;          // optional, shown in the level editor
	bool searchable = false;   // the player can search it (and it can hide something)
	bool destructible = false; // a blast or weapon can destroy it
	int afterSearch = -1;      // picture it turns into once searched (-1 = stays as it is)
	int afterDestroy = -1;     // picture left behind when it is destroyed (-1 = it vanishes)
};

// sprites/objects.png (24x24 pictures, one column, 0 = the top one) and the attributes of each
// picture from sprites/objects.def:
//
//   object <picture> [name] [searchable] [destructible] [after_search <picture>] [after_destroy <picture>]
//   # comments and blank lines are ignored
//
// A picture without a line in the file is a plain object: not searchable, not destructible.
class ObjectSet {
public:
	// False (with a message) if objects.png is missing. A missing or broken objects.def is not fatal:
	// every object is then plain.
	bool load();

	int count() const { return m_sheet.frameCount(); }
	const SpriteSheet& sheet() const { return m_sheet; }
	const ObjectType& type(int picture) const; // an out of range number gives a plain object

private:
	SpriteSheet m_sheet;
	std::vector<ObjectType> m_types;
};
