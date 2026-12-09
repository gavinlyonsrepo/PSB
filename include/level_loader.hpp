#ifndef LEVEL_LOADER_HPP
#define LEVEL_LOADER_HPP

#include <string>
#include <vector>
#include <sstream>

class LevelLoader {
public:
	static bool loadLevelFromFile(const std::string& filename, std::vector<std::vector<int>>& outLevel);
};

#endif // LEVEL_LOADER_HPP
