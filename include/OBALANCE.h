/*
 * Seven Kingdoms: Ancient Adversaries
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

//Filename    : OBALANCE.h
//Description : Race balance values read from balance.txt in the game data
//              directory. Missing values keep the classic game data.

#ifndef __OBALANCE_H
#define __OBALANCE_H

#include <GAMEDEF.h>

class Balance
{
public:
	enum { CLASSIC = -1 };

	int	race_attack_pct[MAX_RACE+1];			// attack damage of the race's soldiers in percent at combat level 0 (indexed by race id)
	int	race_attack_100_pct[MAX_RACE+1];		// the same at combat level 100, in between it blends; CLASSIC = race_attack_pct
	int	race_armor[MAX_RACE+1];					// armor of the race's soldiers, CLASSIC = value of the game data
	int	race_hit_points_pct[MAX_RACE+1];		// hit points of the race's soldiers in percent
	int	race_special_attack_pct[MAX_RACE+1];	// damage of the soldiers' special attacks (those unlocked by combat level) in percent, on top of the attack value

	int	soldier_armor;								// 1 = soldiers use their own armor, 0 = all units use the classic armor of 4

	int	persian_heal_pct;							// Persian god: heal this percentage of the max. hit points, CLASSIC = 1/6 to 1/9
	int	persian_power_pray;						// Persian god: pray points per cast, CLASSIC = game data
	int	persian_cast_range;						// Persian god: cast range, CLASSIC = game data

	int	phoenix_fire_damage;						// Greek Phoenix: damage to each enemy unit below it per fire, 0 = no fire
	int	phoenix_building_damage;				// Greek Phoenix: hit points each enemy building or monster lair below it loses per fire
	int	phoenix_fire_radius;						// Greek Phoenix: radius of the fire in locations
	int	phoenix_fire_interval;					// Greek Phoenix: frames between two fires
	int	phoenix_exist_pray;						// Greek Phoenix: pray points to exist, CLASSIC = game data

	float	attack_factor(int raceId, int combatLevel, int isSpecialAttack);

	int	armor_min_damage_pct;					// a hit does at least this percent of its damage, whatever the armor (0 = classic)
	int	ai_monster_start_years;				// AI kingdoms attack no monster lairs before this many years of play
	int	ai_monster_force_pct;					// AI attacks a lair with this percent of its strength (classic 150)
	int	ai_monster_range;							// AI attacks only lairs within this distance of its largest town, nearest first (0 = classic: any)
	int	monster_early_toughness_pct;			// lairs and monsters near them take 1/(this/100) of the damage at the start ...
	int	monster_early_years;						// ... fading to normal after this many years
	int	monster_attack_gap_days;				// after a lair attacked a kingdom, no lair attacks it for this many days
	float	monster_early_factor();					// current toughness factor (1 = normal)

	int	ai_marine_start_years;					// AI kingdoms build no harbors and ships before this many years of play

	int	hero_points_pct;							// Seat of Power: speed of the hero bar in percent of the god's pray points, 0 = no heroes
	int	hero_cooldown_days;						// days after a hero's death before its Seat of Power can call the next one
	int	hero_hit_points_pct;						// hit points of a hero in percent of a soldier with combat level 100
	int	hero_damage_pct;							// attack damage of a hero in percent
	int	hero_recover_pct;							// healing speed of a hero in percent

	Balance();

	void	reset();
	int	load(const char *fileName);
	void	apply();									// apply to unit_res and god_res after they have been loaded

	static int race_id_by_name(const char *name);
};

extern Balance balance;

#endif
