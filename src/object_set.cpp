#include "object_set.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

bool fail(const std::string& path, int line, const std::string& message) {
	std::cerr << path << ":" << line << ": " << message << "\n";
	return false;
}

} // namespace

bool ObjectSet::load() {
	m_types.clear();
	if (!m_sheet.load(spritePath("objects.png"))) return false;
	m_types.assign(static_cast<std::size_t>(count()), ObjectType());

	const std::string path = spritePath("objects.def");
	std::ifstream file(path);
	if (!file) {
		std::cerr << "No " << path << ": every object is plain (not searchable, not destructible)\n";
		return true;
	}

	std::vector<ObjectType> parsed(static_cast<std::size_t>(count()));

	std::string line;
	int lineNo = 0;
	while (std::getline(file, line)) {
		++lineNo;

		const std::size_t hash = line.find('#');
		if (hash != std::string::npos) line.erase(hash);

		std::istringstream iss(line);
		std::string word;
		if (!(iss >> word)) continue; // blank

		if (word != "object") {
			fail(path, lineNo, "unknown word '" + word + "'; ignoring the whole file");
			return true;
		}

		int picture;
		if (!(iss >> picture) || picture < 0 || picture >= count()) {
			fail(path, lineNo, "expected 'object <picture>' with a picture of objects.png (it has " +
			                   std::to_string(count()) + ", numbered from 0); ignoring the whole file");
			return true;
		}

		ObjectType type;
		std::string token;
		bool first = true;
		while (iss >> token) {
			if (token == "searchable") {
				type.searchable = true;
			} else if (token == "destructible") {
				type.destructible = true;
			} else if (token == "after_search" || token == "after_destroy") {
				int target;
				if (!(iss >> target) || target < 0 || target >= count()) {
					fail(path, lineNo, token + " needs a picture of objects.png; ignoring the whole file");
					return true;
				}
				(token == "after_search" ? type.afterSearch : type.afterDestroy) = target;
			} else if (first) {
				type.name = token; // the first word that is not an attribute is the name
			} else {
				fail(path, lineNo, "unknown word '" + token + "'; ignoring the whole file");
				return true;
			}
			first = false;
		}

		parsed[static_cast<std::size_t>(picture)] = type;
	}

	m_types = std::move(parsed);
	return true;
}

const ObjectType& ObjectSet::type(int picture) const {
	static const ObjectType plain;
	if (picture < 0 || picture >= static_cast<int>(m_types.size())) return plain;
	return m_types[static_cast<std::size_t>(picture)];
}
