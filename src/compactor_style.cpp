#include "compactor_style.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path << ":" << line << ": " << message << "\n";
	return false;
}

} // namespace

bool CompactorStyle::load(const std::string& path, int tileCount) {
	std::ifstream file(path);
	if (!file) return false;

	std::vector<CompactorDef> defs;
	sf::Time step = m_step;
	sf::Time closed = m_closed;

	std::string line;
	int lineNo = 0;
	while (std::getline(file, line)) {
		++lineNo;

		const std::size_t hash = line.find('#');
		if (hash != std::string::npos) line.erase(hash);

		std::istringstream iss(line);
		std::string word;
		if (!(iss >> word)) continue; // blank

		if (word == "compactor") {
			CompactorDef def;
			bool ok = true;
			for (int i = 0; i < 4 && ok; ++i) ok = static_cast<bool>(iss >> def.open[static_cast<std::size_t>(i)]);
			for (int i = 0; i < 4 && ok; ++i) ok = static_cast<bool>(iss >> def.middle[static_cast<std::size_t>(i)]);
			for (int i = 0; i < 4 && ok; ++i) ok = static_cast<bool>(iss >> def.closed[static_cast<std::size_t>(i)]);
			if (!ok) return fail(path, lineNo, "expected 'compactor' followed by 12 tile numbers (open, middle, closed)");

			std::string extra;
			if (iss >> extra) return fail(path, lineNo, "too many numbers");

			for (const auto* group : {&def.open, &def.middle, &def.closed})
				for (const int tile : *group)
					if (tile < 0 || tile >= tileCount)
						return fail(path, lineNo, "tile " + std::to_string(tile) + " is not in the tileset");

			defs.push_back(def);

		} else if (word == "step_ms" || word == "closed_ms") {
			int ms;
			if (!(iss >> ms) || ms <= 0) return fail(path, lineNo, "expected '" + word + " <milliseconds above 0>'");
			(word == "step_ms" ? step : closed) = sf::milliseconds(ms);

		} else {
			return fail(path, lineNo, "unknown word '" + word + "'");
		}
	}

	m_defs = std::move(defs);
	m_step = step;
	m_closed = closed;
	return true;
}
