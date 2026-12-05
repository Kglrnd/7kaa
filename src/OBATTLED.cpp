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

//Filename    : OBATTLED.cpp
//Description : Duel mode for balancing: two armies of soldiers of two races
//              fight each other until one is wiped out.
//
// 7kaa -duel <raceA>,<raceB>,<count>,<combat level> -noif -speed 99 -ailog <file>

#include <OBATTLE.h>
#include <OMOUSECR.h>
#include <CmdLine.h>
#include <OCONFIG.h>
#include <OGAME.h>
#include <OINFO.h>
#include <ONATION.h>
#include <ORACERES.h>
#include <OMONSRES.h>
#include <OUNIT.h>
#include <OUNITRES.h>
#include <OWORLD.h>
#include <OSYS.h>
#include <AiLog.h>
#include <OTOWN.h>
#include <OFIRM.h>
#include <OFIRMID.h>
#include <OREGION.h>

enum { DUEL_COLUMNS = 6, DUEL_GAP = 10, DUEL_MAX_DAYS = 730 };

static int duel_nation_recno[2];
static int duel_start_date;

//-------- Begin of static function count_army --------//
//
static void count_army(int nationRecno, int& unitCount, int& hitPoints)
{
	unitCount = 0;
	hitPoints = 0;

	for( int i=unit_array.size() ; i>0 ; i-- )
	{
		if( unit_array.is_deleted(i) )
			continue;

		Unit* unitPtr = unit_array[i];

		if( unitPtr->nation_recno != nationRecno || !unitPtr->is_visible() || unitPtr->hit_points <= 0 )
			continue;

		unitCount++;
		hitPoints += (int) unitPtr->hit_points;
	}
}
//--------- End of static function count_army ---------//


//-------- Begin of static function order_attack --------//
//
// Order every idle soldier to attack the nearest enemy soldier.
//
static void order_attack(int nationRecno, int enemyNationRecno)
{
	for( int i=unit_array.size() ; i>0 ; i-- )
	{
		if( unit_array.is_deleted(i) )
			continue;

		Unit* unitPtr = unit_array[i];

		if( unitPtr->nation_recno != nationRecno || !unitPtr->is_visible() )
			continue;

		if( unitPtr->action_mode != ACTION_STOP )
			continue;

		int bestDist = 0x7FFFFFFF, bestRecno = 0;

		for( int j=unit_array.size() ; j>0 ; j-- )
		{
			if( unit_array.is_deleted(j) )
				continue;

			Unit* enemyPtr = unit_array[j];

			if( enemyPtr->nation_recno != enemyNationRecno || !enemyPtr->is_visible() )
				continue;

			int dist = abs(enemyPtr->next_x_loc() - unitPtr->next_x_loc()) + abs(enemyPtr->next_y_loc() - unitPtr->next_y_loc());

			if( dist < bestDist )
			{
				bestDist = dist;
				bestRecno = j;
			}
		}

		if( bestRecno )
			unitPtr->attack_unit((short) bestRecno);
	}
}
//--------- End of static function order_attack ---------//


//------ monsters in duels: "race" CmdLine::DUEL_MONSTER_BASE + monster id ------//

static const char* duel_side_name(int race)
{
	return race > CmdLine::DUEL_MONSTER_BASE ? monster_res[race-CmdLine::DUEL_MONSTER_BASE]->name : race_res[race]->name;
}


//-------- Begin of function Battle::run_duel --------//
//
void Battle::run_duel()
{
	info.init_random_seed(cmd_line.rnd);

	world.generate_map();

	config.disable_ai_flag = 1;		// only the soldiers act
	config.blacken_map = 0;
	config.fog_of_war = 0;

	for( int side=0 ; side<2 ; side++ )
	{
		if( cmd_line.duel_race[side] > CmdLine::DUEL_MONSTER_BASE )
			duel_nation_recno[side] = 0;		// monsters are independent, like in the game
		else
			duel_nation_recno[side] = nation_array.new_nation( NATION_AI, cmd_line.duel_race[side], side+1 );
	}

	if( duel_nation_recno[0] && duel_nation_recno[1] )
		nation_array[duel_nation_recno[0]]->set_relation_status(duel_nation_recno[1], NATION_HOSTILE);

	//------- find open land for both armies --------//

	int rows   = (MAX(cmd_line.duel_count, cmd_line.duel_count_b) + DUEL_COLUMNS - 1) / DUEL_COLUMNS;
	int width  = DUEL_COLUMNS*2*2 + DUEL_GAP;
	int height = rows*2;
	int xLoc = 0, yLoc = 0;

	if( !world.locate_space_random(xLoc, yLoc, MAX_WORLD_X_LOC-1, MAX_WORLD_Y_LOC-1,
		 width, height, MAX_WORLD_X_LOC*MAX_WORLD_Y_LOC, 0, 0, UnitRes::mobile_type_to_mask(UNIT_LAND)) )
	{
		ai_log.event(0, "DUEL", "error=no_space");
		return;
	}

	//------- create the soldiers --------//

	for( int side=0 ; side<2 ; side++ )
	{
		int unitId = cmd_line.duel_race[side] > CmdLine::DUEL_MONSTER_BASE ?
						 monster_res[cmd_line.duel_race[side]-CmdLine::DUEL_MONSTER_BASE]->unit_id :
						 race_res[cmd_line.duel_race[side]]->basic_unit_id;

		int count = side ? cmd_line.duel_count_b : cmd_line.duel_count;

		for( int i=0 ; i<count ; i++ )
		{
			int x = xLoc + side*(DUEL_COLUMNS*2 + DUEL_GAP) + (i%DUEL_COLUMNS)*2;
			int y = yLoc + (i/DUEL_COLUMNS)*2;

			int unitRecno = unit_array.add_unit( unitId, duel_nation_recno[side], RANK_SOLDIER, 100, x, y );

			if( !unitRecno )
				continue;

			Unit* unitPtr = unit_array[unitRecno];

			unitPtr->set_combat_level(side ? cmd_line.duel_combat_level_b : cmd_line.duel_combat_level);
			unitPtr->hit_points = unitPtr->max_hit_points;
		}
	}

	duel_start_date = info.game_date;

	if( cmd_line.game_speed >= 0 )
		sys.set_speed(cmd_line.game_speed, COMMAND_AUTO);

	sys.run();
}
//--------- End of function Battle::run_duel ---------//


//-------- Begin of function Battle::duel_next_day --------//
//
// Called every day in a duel: keep the soldiers fighting, end the duel
// when one army is wiped out or after DUEL_MAX_DAYS days.
//
void Battle::duel_next_day()
{
	int unitCount[2], hitPoints[2];

	for( int side=0 ; side<2 ; side++ )
		count_army(duel_nation_recno[side], unitCount[side], hitPoints[side]);

	int days = info.game_date - duel_start_date;

	if( unitCount[0] && unitCount[1] && days < DUEL_MAX_DAYS )
	{
		order_attack(duel_nation_recno[0], duel_nation_recno[1]);
		order_attack(duel_nation_recno[1], duel_nation_recno[0]);
		return;
	}

	//------- the duel is over --------//

	int winner = unitCount[0] && !unitCount[1] ? 1 : ( unitCount[1] && !unitCount[0] ? 2 : 0 );

	ai_log.event(0, "DUEL", "race_a=%s race_b=%s count=%d combat=%d winner=%d days=%d left_a=%d left_b=%d hp_a=%d hp_b=%d count_b=%d combat_b=%d",
		duel_side_name(cmd_line.duel_race[0]), duel_side_name(cmd_line.duel_race[1]),
		cmd_line.duel_count, cmd_line.duel_combat_level, winner, days,
		unitCount[0], unitCount[1], hitPoints[0], hitPoints[1], cmd_line.duel_count_b, cmd_line.duel_combat_level_b);

	ai_log.close();

	sys.signal_exit_flag = 1;
}
//--------- End of function Battle::duel_next_day ---------//


//-------- Begin of function Battle::map_scan_report --------//
//
// -mapscan: log the island the player starts on: its size, other
// kingdoms, independent villages and monster lairs on it.
//
void Battle::map_scan_report()
{
	int playerTownRecno = 0;

	for( int i=town_array.size() ; i>0 ; i-- )
	{
		if( !town_array.is_deleted(i) && town_array[i]->nation_recno == nation_array.player_recno )
		{
			playerTownRecno = i;
			break;
		}
	}

	if( !playerTownRecno )
	{
		ai_log.event(0, "MAPSCAN", "map_id=%d error=no_player_town", cmd_line.rnd);
		return;
	}

	int regionId = town_array[playerTownRecno]->region_id;

	//------- towns and lairs on the player's island -------//

	int otherNationTowns = 0, independentTowns = 0, independentPop = 0, monsterLairs = 0;

	for( int i=town_array.size() ; i>0 ; i-- )
	{
		if( town_array.is_deleted(i) || town_array[i]->region_id != regionId )
			continue;

		Town* townPtr = town_array[i];

		if( townPtr->nation_recno == 0 )
		{
			independentTowns++;
			independentPop += townPtr->population;
		}
		else if( townPtr->nation_recno != nation_array.player_recno )
			otherNationTowns++;
	}

	for( int i=firm_array.size() ; i>0 ; i-- )
	{
		if( !firm_array.is_deleted(i) && firm_array[i]->firm_id == FIRM_MONSTER &&
			 firm_array[i]->region_id == regionId )
		{
			monsterLairs++;
		}
	}

	//------- the largest land region for comparison -------//

	int largestLand = 0, landRegions = 0;

	for( int i=1 ; i<=region_array.region_info_count ; i++ )
	{
		if( region_array[i]->region_type != REGION_LAND )
			continue;

		landRegions++;
		largestLand = MAX(largestLand, region_array[i]->region_size);
	}

	ai_log.event(0, "MAPSCAN", "map_id=%d island_size=%d largest_land=%d land_regions=%d other_kingdoms=%d "
		"villages=%d village_pop=%d monster_lairs=%d ai_count=%d land_mass=%d village_setting=%d monster_type=%d terrain=%d raw_sites=%d random_start=%d race=%d",
		cmd_line.rnd, region_array[regionId]->region_size, largestLand, landRegions, otherNationTowns,
		independentTowns, independentPop, monsterLairs, config.ai_nation_count, config.land_mass,
		config.start_up_independent_town, config.monster_type, config.terrain_set,
		config.start_up_raw_site, config.random_start_up, config.race_id);
}
//--------- End of function Battle::map_scan_report ---------//
