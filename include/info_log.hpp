#pragma once

#include <array>
#include <string>
#include <utility>

// The three text lines of the information box (bottom left of the screen).
// New text appears on the bottom line and pushes older lines up.
class InfoLog {
public:
	static constexpr int kLines = 3;
	static constexpr int kColumns = 33; // 264 px wide box / 8 px glyphs

	// Text longer than one line is wrapped at spaces.
	void add(std::string text) {
		const std::size_t width = static_cast<std::size_t>(kColumns);

		while (text.size() > width) {
			std::size_t cut = text.rfind(' ', width);
			if (cut == std::string::npos || cut == 0) cut = width;

			push(text.substr(0, cut));
			text.erase(0, cut);

			const std::size_t first = text.find_first_not_of(' ');
			text.erase(0, first == std::string::npos ? text.size() : first);
		}
		push(std::move(text));
	}

	const std::string& line(int i) const { return m_lines[static_cast<std::size_t>(i)]; } // 0 = top

private:
	void push(std::string line) {
		for (int i = 0; i < kLines - 1; ++i)
			m_lines[i] = std::move(m_lines[i + 1]);
		m_lines[kLines - 1] = std::move(line);
	}

	std::array<std::string, kLines> m_lines;
};
