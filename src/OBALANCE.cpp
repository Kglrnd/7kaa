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

//Filename    : OBALANCE.cpp
//Description : Race balance values read from balance.txt
//
// Format: one "key = value" per line, '#' starts a comment.
//
//   <race>.attack     = <percent>    attack damage of the race's soldiers
//   <race>.armor      = <armor>      armor of the race's soldiers
//   <race>.hit_points = <percent>    hit points of the race's soldiers
//   <race>.special_attack = <percent> damage of the special attacks a soldier
//                                     learns with combat level (on top of .attack)
//   soldier_armor     = 1|0          soldiers use their own armor
//   persian_god.heal | .power_pray | .range
//   phoenix.fire_damage | .building_damage | .fire_radius | .fire_interval | .exist_pray
//   armor_min_damage  = <percent>  a hit does at least this part of its damage
//   monster.early_toughness | .early_years | .attack_gap_days
//   ai.marine_start_years | ai.monster_start_years | ai.monster_force | ai.monster_range
//   hero.points | .cooldown_days | .hit_points | .damage | .recover
//
// <race> is norman, maya, greek, viking, persian, chinese, japanese,
// egyptian, mughul or zulu.

#include <ALL.h>
#include <OBALANCE.h>
#include <OINFO.h>
#include <ORACERES.h>
#include <OUNITRES.h>
#include <OGODRES.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

Balance balance;

static const char *race_key_array[MAX_RACE] =
	{ "norman", "maya", "greek", "viking", "persian", "chinese", "japanese", "egyptian", "mughul", "zulu" };

Balance::Balance()
{
	reset();
}

//------- Begin of function Balance::reset -------//
//
// Classic values: no change to the game data.
//
void Balance::reset()
{
	for( int i=0 ; i<=MAX_RACE ; i++ )
	{
		race_attack_pct[i] = 100;
		race_attack_100_pct[i] = CLASSIC;
		race_armor[i] = CLASSIC;
		race_hit_points_pct[i] = 100;
		race_special_attack_pct[i] = 100;
	}

	soldier_armor = 0;

	persian_heal_pct = CLASSIC;
	persian_power_pray = CLASSIC;
	persian_cast_range = CLASSIC;

	phoenix_fire_damage = 0;
	phoenix_building_damage = 0;
	phoenix_fire_radius = 1;
	phoenix_fire_interval = 20;
	phoenix_exist_pray = CLASSIC;

	ai_marine_start_years = 0;		// classic: from the start
	ai_monster_start_years = 0;
	monster_early_toughness_pct = 100;
	monster_early_years = 10;
	monster_attack_gap_days = 0;
	ai_monster_force_pct = 150;
	ai_monster_range = 0;
	armor_min_damage_pct = 0;		// classic: armor can take off all but 1/4 hit point

	hero_points_pct = 0;			// no heroes in the classic game
	hero_cooldown_days = 730;
	hero_hit_points_pct = 300;
	hero_damage_pct = 200;
	hero_recover_pct = 300;
}
//------- End of function Balance::reset -------//


int Balance::race_id_by_name(const char *name)
{
	for( int i=0 ; i<MAX_RACE ; i++ )
	{
		if( !strcmp(name, race_key_array[i]) )
			return i+1;
	}
	return 0;
}


//------- Begin of function Balance::load -------//
//
// return: 1 - the file has been read, 0 - no such file
//
int Balance::load(const char *fileName)
{
	reset();

	FILE *fp = fopen(fileName, "r");

	if( !fp )
		return 0;

	char line[256];
	int  lineNo = 0;

	while( fgets(line, sizeof(line), fp) )
	{
		lineNo++;

		char *p = strchr(line, '#');
		if( p )
			*p = 0;

		char key[64];
		int  value;

		if( sscanf(line, " %63[a-z_.] = %d", key, &value) != 2 )
		{
			for( p=line ; *p && isspace((unsigned char)*p) ; p++ );
			if( *p )
				fprintf(stderr, "%s:%d: cannot read this line\n", fileName, lineNo);
			continue;
		}

		char *dot = strchr(key, '.');
		int   raceId = 0;

		if( dot )
		{
			*dot = 0;
			raceId = race_id_by_name(key);
			*dot = '.';
		}

		if( raceId && !strcmp(dot+1, "attack") )
			race_attack_pct[raceId] = value;
		else if( raceId && !strcmp(dot+1, "attack_100") )
			race_attack_100_pct[raceId] = value;
		else if( raceId && !strcmp(dot+1, "armor") )
			race_armor[raceId] = value;
		else if( raceId && !strcmp(dot+1, "hit_points") )
			race_hit_points_pct[raceId] = value;
		else if( raceId && !strcmp(dot+1, "special_attack") )
			race_special_attack_pct[raceId] = value;
		else if( !strcmp(key, "soldier_armor") )
			soldier_armor = value;
		else if( !strcmp(key, "persian_god.heal") )
			persian_heal_pct = value;
		else if( !strcmp(key, "persian_god.power_pray") )
			persian_power_pray = value;
		else if( !strcmp(key, "persian_god.range") )
			persian_cast_range = value;
		else if( !strcmp(key, "phoenix.fire_damage") )
			phoenix_fire_damage = value;
		else if( !strcmp(key, "phoenix.building_damage") )
			phoenix_building_damage = value;
		else if( !strcmp(key, "phoenix.fire_radius") )
			phoenix_fire_radius = value;
		else if( !strcmp(key, "phoenix.exist_pray") )
			phoenix_exist_pray = value;
		else if( !strcmp(key, "phoenix.fire_interval") )
			phoenix_fire_interval = value > 0 ? value : 1;
		else if( !strcmp(key, "armor_min_damage") )
			armor_min_damage_pct = MAX(0, MIN(100, value));
		else if( !strcmp(key, "monster.early_toughness") )
			monster_early_toughness_pct = MAX(100, value);
		else if( !strcmp(key, "monster.early_years") )
			monster_early_years = MAX(1, value);
		else if( !strcmp(key, "monster.attack_gap_days") )
			monster_attack_gap_days = MAX(0, value);
		else if( !strcmp(key, "ai.monster_start_years") )
			ai_monster_start_years = MAX(0, value);
		else if( !strcmp(key, "ai.monster_force") )
			ai_monster_force_pct = MAX(100, value);
		else if( !strcmp(key, "ai.monster_range") )
			ai_monster_range = MAX(0, value);
		else if( !strcmp(key, "ai.marine_start_years") )
			ai_marine_start_years = value > 0 ? value : 0;
		else if( !strcmp(key, "hero.points") )
			hero_points_pct = MAX(0, value);
		else if( !strcmp(key, "hero.cooldown_days") )
			hero_cooldown_days = MAX(0, value);
		else if( !strcmp(key, "hero.hit_points") )
			hero_hit_points_pct = MAX(100, value);
		else if( !strcmp(key, "hero.damage") )
			hero_damage_pct = MAX(100, value);
		else if( !strcmp(key, "hero.recover") )
			hero_recover_pct = MAX(100, value);
		else
			fprintf(stderr, "%s:%d: unknown key %s\n", fileName, lineNo, key);
	}

	fclose(fp);
	return 1;
}
//------- End of function Balance::load -------//


//------- Begin of function Balance::apply -------//
//
// Apply the values to the freshly loaded game data. Called after unit_res,
// god_res and race_res have been initialized.
//
void Balance::apply()
{
	if( !unit_res.balance_applied )
	{
		unit_res.balance_applied = 1;

		for( int raceId=1 ; raceId<=MAX_RACE ; raceId++ )
		{
			UnitInfo* unitInfo = unit_res[ race_res[raceId]->basic_unit_id ];

			//--- attack damage: applied in Unit::actual_damage() with attack_factor(), by combat level ---//

			//------- armor and hit points -------//

			if( race_armor[raceId] != CLASSIC )
				unitInfo->armor = race_armor[raceId];

			if( race_hit_points_pct[raceId] != 100 )
				unitInfo->hit_points = unitInfo->hit_points * race_hit_points_pct[raceId] / 100;
		}
	}

	if( !god_res.balance_applied )
	{
		god_res.balance_applied = 1;

		GodInfo* godInfo = god_res[GOD_PERSIAN];

		if( persian_power_pray != CLASSIC )
			godInfo->power_pray_points = persian_power_pray;

		if( persian_cast_range != CLASSIC )
			godInfo->cast_power_range = persian_cast_range;

		if( phoenix_exist_pray != CLASSIC )
			god_res[GOD_GREEK]->exist_pray_points = phoenix_exist_pray;
	}
}
//------- End of function Balance::apply -------//


//------- Begin of function Balance::attack_factor -------//
//
// The factor for the attack damage of a soldier of the given race:
// <race>.attack at combat level 0, <race>.attack_100 at level 100,
// blended in between; special attacks also get <race>.special_attack.
//
float Balance::attack_factor(int raceId, int combatLevel, int isSpecialAttack)
{
	if( raceId < 1 || raceId > MAX_RACE )
		return 1.0f;

	float pct = (float) race_attack_pct[raceId];

	if( race_attack_100_pct[raceId] != CLASSIC )
		pct += (race_attack_100_pct[raceId] - race_attack_pct[raceId]) * MAX(0, MIN(100, combatLevel)) / 100.0f;

	if( isSpecialAttack )
		pct = pct * race_special_attack_pct[raceId] / 100;

	return pct / 100;
}
//------- End of function Balance::attack_factor -------//


//------- Begin of function Balance::monster_early_factor -------//
//
// Lairs are meant for the later game: at the start the lairs and the
// monsters near them take only 1/factor of the damage; the factor falls
// to 1 after monster_early_years.
//
float Balance::monster_early_factor()
{
	if( monster_early_toughness_pct <= 100 )
		return 1.0f;

	float years = (float) (info.game_date - info.game_start_date) / 365;

	if( years >= monster_early_years )
		return 1.0f;

	return 1.0f + (monster_early_toughness_pct - 100) / 100.0f * (1.0f - years / monster_early_years);
}
//------- End of function Balance::monster_early_factor -------//
