#include "level_loader.hpp"
#include <fstream>
#include <iostream>

bool LevelLoader::loadLevelFromFile(const std::string& filename, std::vector<std::vector<int>>& outLevel) {
	std::ifstream file(filename);
	if (!file.is_open()) {
		std::cerr << "Failed to open level file: " << filename << "\n";
		return false;
	}
	// check if file is empty
	if (file.peek() == std::ifstream::traits_type::eof()) {
		std::cerr << "Level file is empty: " << filename << "\n";
		return false;
	}
	
	std::string line;
	std::vector<std::vector<int>> level;

	while (std::getline(file, line)) {
		std::istringstream iss(line);
		std::vector<int> row;
		int tile;

		while (iss >> tile) {
			row.push_back(tile);
		}

		if (!row.empty()) {
			level.push_back(row);
		}
	}

	if (level.empty()) {
		std::cerr << "Loaded level is empty.\n";
		return false;
	}

	outLevel = level;
	return true;
}

