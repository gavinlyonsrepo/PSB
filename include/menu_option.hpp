// menu_option.hpp
#pragma once

// Order = order on screen. MainMenu::m_options must list labels in the same order.
enum class MenuOption {
	StartGame,
	SelectLevel,
	Difficulty,
	LevelEditor,
	Settings,
	Exit,
	Count
};
