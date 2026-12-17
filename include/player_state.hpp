#pragma once

#include <algorithm>

// Order = order of the pictures in weapons.png / items.png / keys.png
enum Weapon : int { Pistol, Plasma, kWeaponCount };
enum Item : int { Medkit, Emp, Magnet, Bomb, kItemCount };
enum KeyCard : int { RedKey, GreenKey, BlueKey, kKeyCount };

// Everything the side panel shows.
struct PlayerState {
	static constexpr int kMaxHealth = 12;

	int health = kMaxHealth;

	int weapon = Pistol; // selected weapon
	bool hasWeapon[kWeaponCount] = {true, false};
	int ammo[kWeaponCount] = {25, 0}; // the player starts with the pistol and 25 ammo

	int item = Medkit; // selected item
	int items[kItemCount] = {0, 0, 0, 0};

	bool keys[kKeyCount] = {false, false, false};

	// Select the next weapon the player owns.
	void nextWeapon() {
		for (int i = 1; i <= kWeaponCount; ++i) {
			const int w = (weapon + i) % kWeaponCount;
			if (hasWeapon[w]) {
				weapon = w;
				return;
			}
		}
	}

	// Select the next item the player has at least one of.
	void nextItem() {
		for (int i = 1; i <= kItemCount; ++i) {
			const int n = (item + i) % kItemCount;
			if (items[n] > 0) {
				item = n;
				return;
			}
		}
	}

	void changeHealth(int delta) { health = std::clamp(health + delta, 0, kMaxHealth); }

	// 6 faces: 12-11 health = 0 (unhurt) ... 2-0 health = 5 (nearly dead)
	int faceFrame() const { return std::min(5, (kMaxHealth - health) / 2); }
};
