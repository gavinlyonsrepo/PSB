#pragma once

#include <string>

#include "difficulty.hpp"

// Handed from the game to the end screen (App keeps it between the two).
struct GameResult {
	bool won = false;
	std::string scenario;     // level name
	int elapsedSeconds = 0;   // game time, not counting pauses
	int robotsRemaining = 0;
	int secretsRemaining = 0;
	Difficulty difficulty = Difficulty::Medium;
};
