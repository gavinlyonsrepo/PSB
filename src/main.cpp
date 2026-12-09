#include <SFML/Graphics.hpp>
#include "main_menu.hpp"
#include "game.hpp"
#include "level_selector.hpp"
#include "level_editor.hpp"

int main() {
	sf::RenderWindow window(sf::VideoMode(800, 400), "Revenge of the Robots");
	while (window.isOpen()) {
		MainMenu menu(window);
		MenuOption choice = menu.run();
		std::string selectedLevel = menu.getSelectedLevelName(); // e.g., "Level 1"
		//std::string selectedLevelPath = menu.getSelectedLevelPath(); 
		std::string selectedLevelPath = "../assets/levels/" + selectedLevel + ".txt";

		switch (choice) {
			case MenuOption::StartGame: {
				std::string selectedLevel = menu.getSelectedLevelPath(); // Only fetch here
				Game game(selectedLevel);
				game.run();
				break;
			}
			case MenuOption::SelectLevel: {
				break;
			}
			case MenuOption::LevelEditor: {
				LevelEditor editor(window,menu.getSelectedLevelPath());
				editor.run();
				break;
			}
			case MenuOption::Exit:
			default:
				window.close();
				break;
		}
	}
	return 0;
}
