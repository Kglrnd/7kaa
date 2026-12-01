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

//Filename    : AiLog.cpp
//Description : Log of AI decisions for analysing and tuning the AI.

#include <AiLog.h>
#include <stdarg.h>
#include <ONATION.h>
#include <OTOWN.h>
#include <OINFO.h>
#include <ORACERES.h>
#include <OTALKRES.h>
#include <OWORLD.h>
#include <OMISC.h>

AiLog ai_log;

AiLog::AiLog()
{
	fp = NULL;
	summary_written = 0;
}

AiLog::~AiLog()
{
	close();
}

int AiLog::open(const char *path)
{
	close();
	fp = fopen(path, "w");
	if( !fp )
		return 0;
	setvbuf(fp, NULL, _IOFBF, 1<<16);
	summary_written = 0;
	return 1;
}

void AiLog::close()
{
	if( fp )
	{
		fclose(fp);
		fp = NULL;
	}
}

void AiLog::event(int nationRecno, const char *eventName, const char *format, ...)
{
	if( !fp )
		return;

	fprintf(fp, "%04d-%02d-%02d\t", info.game_year, info.game_month, info.game_day);
	if( nationRecno > 0 )
		fprintf(fp, "N%d\t", nationRecno);
	else
		fputs("-\t", fp);
	fprintf(fp, "%s\t", eventName);

	va_list args;
	va_start(args, format);
	vfprintf(fp, format, args);
	va_end(args);

	fputc('\n', fp);
}

const char *AiLog::relation_name(int status)
{
	switch( status )
	{
		case NATION_HOSTILE:  return "hostile";
		case NATION_TENSE:    return "tense";
		case NATION_NEUTRAL:  return "neutral";
		case NATION_FRIENDLY: return "friendly";
		case NATION_ALLIANCE: return "alliance";
	}
	return "unknown";
}

const char *AiLog::talk_name(int talkId)
{
	static const char *names[] =
	{
		"none",
		"propose_trade_treaty",
		"propose_friendly_treaty",
		"propose_alliance_treaty",
		"end_trade_treaty",
		"end_friendly_treaty",
		"end_alliance_treaty",
		"request_military_aid",
		"request_trade_embargo",
		"request_cease_war",
		"request_declare_war",
		"request_buy_food",
		"declare_war",
		"give_tribute",
		"demand_tribute",
		"give_aid",
		"demand_aid",
		"give_tech",
		"demand_tech",
		"request_surrender",
		"surrender",
		"propose_offensive_pact",
		"call_to_arms",
	};
	if( talkId < 0 || talkId >= (int)(sizeof(names)/sizeof(names[0])) )
		return "unknown";
	return names[talkId];
}

static int count_towns(int nationRecno)
{
	int count = 0;
	for( int i=town_array.size() ; i>0 ; i-- )
	{
		if( !town_array.is_deleted(i) && town_array[i]->nation_recno == nationRecno )
			count++;
	}
	return count;
}

//------- Begin of function AiLog::game_start -------//
//
// Write one NATION line per kingdom with its race, type and AI personality.
//
void AiLog::game_start()
{
	if( !fp )
		return;

	summary_written = 0;

	for( int i=1 ; i<=nation_array.size() ; i++ )
	{
		if( nation_array.is_deleted(i) )
			continue;

		Nation *n = nation_array[i];

		event(i, "NATION",
			"race=%s ai=%d archetype=%s military_dev=%d economic_dev=%d peacefulness=%d courage=%d"
			" force_projection=%d trading=%d allying=%d honesty=%d forgiveness=%d"
			" spy=%d use_marine=%d attack_monster=%d cash_reserve=%d",
			race_res[n->race_id]->name, n->is_ai(), Nation::archetype_name(n->ai_archetype),
			n->pref_military_development, n->pref_economic_development,
			n->pref_peacefulness, n->pref_military_courage,
			n->pref_force_projection, n->pref_trading_tendency,
			n->pref_allying_tendency, n->pref_honesty, n->pref_forgiveness,
			n->pref_spy, n->pref_use_marine, n->pref_attack_monster,
			n->pref_cash_reserve);
	}
}
//------- End of function AiLog::game_start -------//

//------- Begin of function AiLog::yearly_snapshot -------//
//
// Write one STATS line per kingdom with its key figures and relations.
//
void AiLog::yearly_snapshot()
{
	if( !fp )
		return;

	for( int i=1 ; i<=nation_array.size() ; i++ )
	{
		if( nation_array.is_deleted(i) )
			continue;

		Nation *n = nation_array[i];

		char relStr[MAX_NATION*16];
		int  len = 0;
		relStr[0] = 0;

		for( int j=1 ; j<=nation_array.size() ; j++ )
		{
			if( j==i || nation_array.is_deleted(j) )
				continue;
			NationRelation *rel = n->get_relation(j);
			if( !rel->has_contact )
				continue;
			len += snprintf(relStr+len, sizeof(relStr)-len, "%sN%d:%s",
				len ? "," : "", j, relation_name(rel->status));
			if( len >= (int)sizeof(relStr) )
				break;
		}

		event(i, "STATS",
			"pop=%d towns=%d firms=%d units=%d generals=%d ships=%d spies=%d"
			" cash=%.0f food=%.0f reputation=%.0f rank_pop=%d rank_mil=%d"
			" rank_eco=%d rank_overall=%d at_war=%d goal=%s goal_target=%d sales=%.0f exports=%.0f imports=%.0f"
			" kills=%d losses=%d firms_destroyed=%d retreats=%d relations=%s",
			n->all_population(), count_towns(i), n->total_firm_count,
			n->total_unit_count, n->total_general_count, n->total_ship_count,
			n->total_spy_count, n->cash, n->food, n->reputation,
			n->population_rank_rating(), n->military_rank_rating(),
			n->economic_rank_rating(), n->overall_rank_rating(),
			n->is_at_war(), Nation::goal_name(n->ai_goal), n->ai_goal_target,
			n->income_365days(INCOME_SELL_GOODS), n->income_365days(INCOME_EXPORTS), n->expense_365days(EXPENSE_IMPORTS),
			n->enemy_soldier_killed, n->own_soldier_killed, n->enemy_firm_destroyed, n->ai_retreat_count,
			relStr[0] ? relStr : "none");

		n->ai_retreat_count = 0;		// counted per year
	}

	//------- world: plants, and how many of them block a passage -------//

	int plantCount = 0, blockingCount = 0, nearBuildingCount = 0;

	for( int y=0 ; y<world.max_y_loc ; y++ )
	{
		for( int x=0 ; x<world.max_x_loc ; x++ )
		{
			if( !world.get_loc(x,y)->is_plant() )
				continue;

			plantCount++;

			if( world.plant_would_block_path(x,y) )
				blockingCount++;

			if( world.plant_near_building(x,y) )
				nearBuildingCount++;
		}
	}

	event(0, "WORLD", "plants=%d counted=%d limit=%d blocking=%d near_building=%d",
		plantCount, world.plant_count, world.plant_limit, blockingCount, nearBuildingCount);

	//------- territory: land under a kingdom's influence, independent villages left -------//

	int landCount = 0, ownedCount = 0;

	for( int y=0 ; y<world.max_y_loc ; y++ )
	{
		for( int x=0 ; x<world.max_x_loc ; x++ )
		{
			Location* locPtr = world.get_loc(x,y);

			if( locPtr->sailable() )
				continue;

			landCount++;

			if( locPtr->power_nation_recno )
				ownedCount++;
		}
	}

	int indepTowns = 0, indepPop = 0, nearCount = 0, nearRaceCount = 0, resistanceSum = 0, lowResistanceCount = 0;

	for( int i=town_array.size() ; i>0 ; i-- )
	{
		if( town_array.is_deleted(i) || town_array[i]->nation_recno )
			continue;

		indepTowns++;
		indepPop += town_array[i]->population;

		//--- within 90 locations of a kingdom's town (the AI's capture range), and does that kingdom have the village's race ---//

		Town* indepTown = town_array[i];
		int   isNear = 0, hasRace = 0;

		for( int j=town_array.size() ; j>0 ; j-- )
		{
			if( town_array.is_deleted(j) || !town_array[j]->nation_recno )
				continue;

			Town* ownTown = town_array[j];

			if( ownTown->region_id != indepTown->region_id ||
				 misc.points_distance(ownTown->center_x, ownTown->center_y, indepTown->center_x, indepTown->center_y) > 90 )
				continue;

			isNear = 1;

			Nation* nationPtr = nation_array[ownTown->nation_recno];
			int raceId = indepTown->majority_race();

			for( int k=nationPtr->ai_town_count-1 ; k>=0 ; k-- )
			{
				if( town_array[ nationPtr->ai_town_array[k] ]->race_pop_array[raceId-1] > 0 )
				{
					hasRace = 1;
					break;
				}
			}

			if( hasRace )
			{
				int resistance = indepTown->average_resistance(ownTown->nation_recno);
				resistanceSum += resistance;
				if( resistance < 50 - nationPtr->pref_peacefulness/5 )
					lowResistanceCount++;
				break;
			}
		}

		nearCount += isNear;
		nearRaceCount += hasRace;
	}

	event(0, "TERRITORY", "land_owned=%d%% independent_towns=%d independent_pop=%d near=%d near_with_race=%d resistance=%d low_resistance=%d",
		landCount ? 100*ownedCount/landCount : 0, indepTowns, indepPop, nearCount, nearRaceCount,
		nearRaceCount ? resistanceSum/nearRaceCount : 0, lowResistanceCount);

	fflush(fp);
}
//------- End of function AiLog::yearly_snapshot -------//

//------- Begin of function AiLog::game_summary -------//
//
// Write the final ranking once, when the game ends.
//
void AiLog::game_summary(int winNationRecno, const char *reason)
{
	if( !fp || summary_written )
		return;

	summary_written = 1;

	yearly_snapshot();

	event(0, "GAME_END", "reason=%s winner=%s%d survivors=%d",
		reason, winNationRecno ? "N" : "", winNationRecno, nation_array.nation_count);

	for( int i=1 ; i<=nation_array.size() ; i++ )
	{
		if( nation_array.is_deleted(i) )
			continue;
		event(i, "FINAL", "rank_overall=%d", nation_array[i]->overall_rank_rating());
	}

	fflush(fp);
}
//------- End of function AiLog::game_summary -------//
