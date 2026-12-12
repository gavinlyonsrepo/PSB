#pragma once

enum class Difficulty { Easy, Medium, Hard };

inline const char* toString(Difficulty d) {
	switch (d) {
		case Difficulty::Easy:   return "Easy";
		case Difficulty::Medium: return "Medium";
		case Difficulty::Hard:   return "Hard";
	}
	return "?";
}
