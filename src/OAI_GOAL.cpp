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

//Filename    : OAI_GOAL.cpp
//Description : AI archetypes and long-term goals
//
// Every kingdom gets one of four archetypes. The archetype sets the
// personality values around a coherent profile instead of rolling each of
// them on its own. Every few years the kingdom picks a long-term goal that
// fits its archetype and the situation. While the goal runs it shifts some
// personality values and steers the choice of war targets, spies and pacts.

#include <ONATION.h>
#include <OTOWN.h>
#include <OFIRM.h>
#include <OSPY.h>
#include <OINFO.h>
#include <OCONFIG.h>
#include <OMISC.h>
#include <AiLog.h>
#include "gettext.h"

//------- personality profiles of the archetypes -------//
//
// Only the listed values follow the profile (center +/- PROFILE_SPREAD),
// all others stay random as before.

enum { PROFILE_SPREAD = 15 };

struct ArchetypePref
{
	char Nation::*pref;
	char			center;
};

static const ArchetypePref conqueror_profile[] =
{
	{ &Nation::pref_military_development, 65 },		// higher starves the economy: no mines until many jobless
	{ &Nation::pref_peacefulness,         20 },
	{ &Nation::pref_military_courage,     80 },
	{ &Nation::pref_trading_tendency,     35 },
	{ &Nation::pref_allying_tendency,     55 },		// allies for offensive pacts; alone it gets overrun
	{ &Nation::pref_honesty,              50 },
	{ &Nation::pref_cash_reserve,         45 },
	{ NULL, 0 }
};

static const ArchetypePref trader_profile[] =
{
	{ &Nation::pref_force_projection,     30 },
	{ &Nation::pref_military_development, 25 },
	{ &Nation::pref_inc_pop_by_capture,   35 },
	{ &Nation::pref_peacefulness,         75 },
	{ &Nation::pref_military_courage,     35 },
	{ &Nation::pref_trading_tendency,     90 },
	{ &Nation::pref_allying_tendency,     70 },
	{ &Nation::pref_honesty,              75 },
	{ &Nation::pref_forgiveness,          65 },
	{ &Nation::pref_collect_tax,          40 },
	{ &Nation::pref_use_marine,           70 },
	{ &Nation::pref_cash_reserve,         70 },
	{ &Nation::pref_spy,                  30 },
	{ NULL, 0 }
};

static const ArchetypePref builder_profile[] =
{
	{ &Nation::pref_force_projection,       20 },
	{ &Nation::pref_military_development,   50 },
	{ &Nation::pref_inc_pop_by_capture,     35 },
	{ &Nation::pref_peacefulness,           70 },
	{ &Nation::pref_military_courage,       60 },
	{ &Nation::pref_territorial_cohesiveness, 90 },
	{ &Nation::pref_honesty,                85 },
	{ &Nation::pref_town_harmony,           80 },
	{ &Nation::pref_loyalty_concern,        80 },
	{ &Nation::pref_forgiveness,            60 },
	{ &Nation::pref_counter_spy,            80 },
	{ &Nation::pref_food_reserve,           70 },
	{ &Nation::pref_repair_concern,         90 },
	{ NULL, 0 }
};

static const ArchetypePref schemer_profile[] =
{
	{ &Nation::pref_military_development, 50 },
	{ &Nation::pref_peacefulness,         40 },
	{ &Nation::pref_military_courage,     50 },
	{ &Nation::pref_trading_tendency,     55 },
	{ &Nation::pref_allying_tendency,     80 },
	{ &Nation::pref_honesty,              10 },
	{ &Nation::pref_forgiveness,          30 },
	{ &Nation::pref_diplomacy_retry,      80 },
	{ &Nation::pref_spy,                  90 },
	{ &Nation::pref_counter_spy,          70 },
	{ NULL, 0 }
};

static const ArchetypePref* archetype_profile_array[MAX_AI_ARCHETYPE] =
{
	NULL, conqueror_profile, trader_profile, builder_profile, schemer_profile
};

//------- how likely each archetype picks each goal -------//

static const short goal_weight_array[MAX_AI_ARCHETYPE][MAX_AI_GOAL] =
{
	//            none  expand  arm  conquer  trade  secure  topple
	/* none   */ { 0,    40,    10,    10,     20,    10,     10 },
	/* conq.  */ { 0,    20,    25,    45,      0,     0,     10 },
	/* trader */ { 0,    30,     5,     0,     45,    15,      5 },
	/* builder*/ { 0,    35,    15,     5,     10,    35,      0 },
	/* schemer*/ { 0,    20,    10,    20,     15,     0,     35 },
};

//------- personality shifts while a goal runs -------//
//
// Slots: military development, peacefulness, courage, trading, allying, spy

static char Nation::* const goal_pref_array[AI_GOAL_PREF_COUNT] =
{
	&Nation::pref_military_development,
	&Nation::pref_peacefulness,
	&Nation::pref_military_courage,
	&Nation::pref_trading_tendency,
	&Nation::pref_allying_tendency,
	&Nation::pref_spy,
};

static const char goal_pref_shift_array[MAX_AI_GOAL][AI_GOAL_PREF_COUNT] =
{
	//          mil  peace courage trade  ally  spy
	/* none   */ {  0,   0,    0,     0,    0,    0 },
	/* expand */ {-10,  15,    0,     0,    0,    0 },
	/* arm    */ { 10,  10,   10,     0,   10,    0 },
	/* conquer*/ { 10, -30,   20,     0,    0,    0 },
	/* trade  */ {-20,  25,    0,    35,   15,    0 },
	/* secure */ {  5,  30,  -10,     0,   30,    0 },
	/* topple */ {  0, -10,    0,     0,   30,   30 },
};

static const char goal_years_array[MAX_AI_GOAL] = { 0, 3, 3, 5, 4, 3, 5 };

static int clamp_pref(int value)
{
	return value < 0 ? 0 : (value > 100 ? 100 : value);
}

//--------- Begin of function Nation::init_archetype --------//
//
// Called by init_personalty() after the personality values have been rolled.
//
void Nation::init_archetype()
{
	if( is_ai() )
		ai_archetype = AI_ARCHETYPE_CONQUEROR + misc.random(MAX_AI_ARCHETYPE-1);
	else
		ai_archetype = AI_ARCHETYPE_NONE;		// the AI uses the "none" goal weights if it ever takes over

	for( const ArchetypePref* p = archetype_profile_array[(int)ai_archetype] ; p && p->pref ; p++ )
		this->*(p->pref) = clamp_pref( p->center - PROFILE_SPREAD + misc.random(PROFILE_SPREAD*2+1) );

	pref_economic_development = 100 - pref_military_development;
	pref_inc_pop_by_growth    = 100 - pref_inc_pop_by_capture;

	ai_goal = AI_GOAL_NONE;
	ai_goal_target = 0;
	ai_goal_start_date = 0;
	ai_goal_end_date = 0;
	ai_goal_start_value = 0;
	memset( ai_goal_pref_delta, 0, sizeof(ai_goal_pref_delta) );
	ai_last_goal = AI_GOAL_NONE;
	ai_last_goal_success = 0;

	ai_retreat_count = 0;
}
//---------- End of function Nation::init_archetype --------//


//--------- Begin of function Nation::archetype_name --------//
//
// Short English names for the AI log.
//
const char* Nation::archetype_name(int archetype)
{
	static const char* nameArray[MAX_AI_ARCHETYPE] = { "none", "conqueror", "trader", "builder", "schemer" };

	return archetype >= 0 && archetype < MAX_AI_ARCHETYPE ? nameArray[archetype] : "?";
}

const char* Nation::goal_name(int goal)
{
	static const char* nameArray[MAX_AI_GOAL] = { "none", "expand", "arm", "conquer", "trade", "secure", "topple" };

	return goal >= 0 && goal < MAX_AI_GOAL ? nameArray[goal] : "?";
}
//---------- End of function Nation::archetype_name --------//


//--------- Begin of function Nation::archetype_str --------//
//
// Translated names for the kingdom report.
//
const char* Nation::archetype_str()
{
	switch( ai_archetype )
	{
		case AI_ARCHETYPE_CONQUEROR:	return _("Conqueror");
		case AI_ARCHETYPE_TRADER:		return _("Trader");
		case AI_ARCHETYPE_BUILDER:		return _("Builder");
		case AI_ARCHETYPE_SCHEMER:		return _("Schemer");
	}
	return "";
}

const char* Nation::goal_str()
{
	switch( ai_goal )
	{
		case AI_GOAL_EXPAND:		return _("Expand the Kingdom");
		case AI_GOAL_ARM:			return _("Build up the Army");
		case AI_GOAL_CONQUER:	return _("Conquer a Kingdom");
		case AI_GOAL_TRADE:		return _("Become a Trade Power");
		case AI_GOAL_SECURE:		return _("Secure the Realm");
		case AI_GOAL_TOPPLE:		return _("Bring Down the Leader");
	}
	return _("None");
}
//---------- End of function Nation::archetype_str --------//


//--------- Begin of static function has_spy_in_nation --------//
//
// Whether the viewing nation has a spy in a town or building of the nation.
//
static int has_spy_in_nation(int viewingNationRecno, int nationRecno)
{
	for( int i=spy_array.size() ; i>0 ; i-- )
	{
		if( spy_array.is_deleted(i) )
			continue;

		Spy* spyPtr = spy_array[i];

		if( spyPtr->true_nation_recno != viewingNationRecno )
			continue;

		if( spyPtr->spy_place == SPY_TOWN )
		{
			if( !town_array.is_deleted(spyPtr->spy_place_para) &&
				 town_array[spyPtr->spy_place_para]->nation_recno == nationRecno )
			{
				return 1;
			}
		}
		else if( spyPtr->spy_place == SPY_FIRM )
		{
			if( !firm_array.is_deleted(spyPtr->spy_place_para) &&
				 firm_array[spyPtr->spy_place_para]->nation_recno == nationRecno )
			{
				return 1;
			}
		}
	}

	return 0;
}
//---------- End of static function has_spy_in_nation --------//


//--------- Begin of function Nation::is_archetype_known_by --------//
//
// Other kingdoms learn the character of a kingdom after two years of
// contact, or at once with a spy in its towns or buildings.
//
int Nation::is_archetype_known_by(int viewingNationRecno)
{
	if( !is_ai() || ai_archetype == AI_ARCHETYPE_NONE )
		return 0;

	if( config.show_ai_info )
		return 1;

	if( viewingNationRecno == nation_recno || nation_array.is_deleted(viewingNationRecno) )
		return 0;

	NationRelation* nationRelation = nation_array[viewingNationRecno]->get_relation(nation_recno);

	if( nationRelation->has_contact &&
		 info.game_date >= nationRelation->contact_date + 365*2 )
	{
		return 1;
	}

	return has_spy_in_nation(viewingNationRecno, nation_recno);
}
//---------- End of function Nation::is_archetype_known_by --------//


//--------- Begin of function Nation::is_goal_known_by --------//
//
// The current goal is a secret only spies can find out.
//
int Nation::is_goal_known_by(int viewingNationRecno)
{
	if( !is_ai() || ai_goal == AI_GOAL_NONE )
		return 0;

	if( config.show_ai_info )
		return 1;

	if( viewingNationRecno == nation_recno || nation_array.is_deleted(viewingNationRecno) )
		return 0;

	return has_spy_in_nation(viewingNationRecno, nation_recno);
}
//---------- End of function Nation::is_goal_known_by --------//


//--------- Begin of function Nation::nation_distance --------//
//
// The distance between our nearest town and the nearest town of the
// given nation on the same land. 0x7FFF if no town of it can be reached
// by land.
//
int Nation::nation_distance(int nationRecno)
{
	int minDistance = 0x7FFF;

	for( int i=town_array.size() ; i>0 ; i-- )
	{
		if( town_array.is_deleted(i) )
			continue;

		Town* ourTown = town_array[i];

		if( ourTown->nation_recno != nation_recno )
			continue;

		for( int j=town_array.size() ; j>0 ; j-- )
		{
			if( town_array.is_deleted(j) )
				continue;

			Town* theirTown = town_array[j];

			if( theirTown->nation_recno != nationRecno ||
				 theirTown->region_id != ourTown->region_id )
			{
				continue;
			}

			int distance = misc.points_distance( ourTown->center_x, ourTown->center_y,
															 theirTown->center_x, theirTown->center_y );

			if( distance < minDistance )
				minDistance = distance;
		}
	}

	return minDistance;
}
//---------- End of function Nation::nation_distance --------//


//--------- Begin of function Nation::ai_goal_is_target --------//

int Nation::ai_goal_is_target(int nationRecno)
{
	return nationRecno && ai_goal_target == nationRecno &&
			 (ai_goal == AI_GOAL_CONQUER || ai_goal == AI_GOAL_TOPPLE);
}
//---------- End of function Nation::ai_goal_is_target --------//


//--------- Begin of function Nation::ai_goal_is_peaceful --------//
//
// While building up the army, trading or securing the realm we do not
// start new wars.
//
int Nation::ai_goal_is_peaceful()
{
	return ai_goal == AI_GOAL_ARM || ai_goal == AI_GOAL_TRADE || ai_goal == AI_GOAL_SECURE;
}
//---------- End of function Nation::ai_goal_is_peaceful --------//


//--------- Begin of function Nation::ai_goal_attack_bonus --------//
//
// Added to the rating of a nation as target of a secret attack.
//
int Nation::ai_goal_attack_bonus(int nationRecno)
{
	if( ai_goal_is_target(nationRecno) )
		return ai_goal == AI_GOAL_CONQUER ? 150 : 80;

	switch( ai_goal )
	{
		case AI_GOAL_ARM:		return -40;
		case AI_GOAL_TRADE:	return -100;
		case AI_GOAL_SECURE:	return -150;
		case AI_GOAL_CONQUER:
		case AI_GOAL_TOPPLE:	return -30;		// focus on the target
	}

	return 0;
}
//---------- End of function Nation::ai_goal_attack_bonus --------//


//--------- Begin of function Nation::think_goal_choose_conquer_target --------//
//
// The kingdom we can conquer best: clearly weaker than us, near, reachable by land.
// Human and AI kingdoms are rated alike.
//
// return: <int> nation recno of the target, 0 if there is none.
//
int Nation::think_goal_choose_conquer_target()
{
	int ourMilitary = military_rank_rating();
	int bestRating = 0, bestNationRecno = 0;

	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i == nation_recno )
			continue;

		NationRelation* nationRelation = get_relation(i);

		if( !nationRelation->has_contact )
			continue;

		if( nationRelation->status == NATION_ALLIANCE )
			continue;

		if( is_treaty_binding(i) && pref_honesty >= 30 )
			continue;

		Nation* nationPtr = nation_array[i];

		if( nationPtr->total_population == 0 )
			continue;

		int distance = nation_distance(i);

		if( distance == 0x7FFF )
			continue;

		//--- we need a clear edge over the target and its defensive allies (110% to 135%) ---//

		int targetMilitary = nationPtr->military_rank_rating() + defensive_allies_military(i) / 2;

		if( ourMilitary * 100 < targetMilitary * (135 - pref_military_courage/4) )
			continue;

		int rating = ( ourMilitary - targetMilitary ) * 2
						 + nationPtr->total_population / 10
						 - distance / 2
						 - nationRelation->ai_relation_level / 4;

		if( nationRelation->status == NATION_HOSTILE )		// already at war: finish it
			rating += 20;

		if( rating > bestRating )
		{
			bestRating = rating;
			bestNationRecno = i;
		}
	}

	return bestNationRecno;
}
//---------- End of function Nation::think_goal_choose_conquer_target --------//


//--------- Begin of function Nation::apply_goal_prefs --------//
//
// <int> sign - 1 to apply the personality shifts of the current goal,
//             -1 to undo them.
//
void Nation::apply_goal_prefs(int sign)
{
	for( int i=0 ; i<AI_GOAL_PREF_COUNT ; i++ )
	{
		char Nation::*pref = goal_pref_array[i];

		if( sign > 0 )
		{
			int oldValue = this->*pref;
			int newValue = clamp_pref( oldValue + goal_pref_shift_array[(int)ai_goal][i] );

			this->*pref = newValue;
			ai_goal_pref_delta[i] = newValue - oldValue;
		}
		else
		{
			this->*pref = clamp_pref( this->*pref - ai_goal_pref_delta[i] );
			ai_goal_pref_delta[i] = 0;
		}
	}

	pref_economic_development = 100 - pref_military_development;
}
//---------- End of function Nation::apply_goal_prefs --------//


//--------- Begin of function Nation::start_goal --------//

void Nation::start_goal(int goal, int target, int years, int startValue)
{
	ai_goal = goal;
	ai_goal_target = target;
	ai_goal_start_date = info.game_date;
	ai_goal_end_date = info.game_date + years * 365;
	ai_goal_start_value = startValue;

	apply_goal_prefs(1);

	//--- an attack goal: plan the attack on the target right away ---//

	if( target && goal == AI_GOAL_CONQUER &&
		 get_relation(target)->status != NATION_HOSTILE &&
		 !get_relation(target)->ai_secret_attack )
	{
		get_relation(target)->ai_secret_attack = 1;
	}

	AI_LOG(nation_recno, "GOAL", "archetype=%s goal=%s target=%s%d years=%d value=%d",
		archetype_name(ai_archetype), goal_name(goal), target ? "N" : "", target, years, startValue);
}
//---------- End of function Nation::start_goal --------//


//--------- Begin of function Nation::end_goal --------//
//
// <char*> result - "success", "fail", "timeout" or "target_gone"
//
void Nation::end_goal(const char* result)
{
	AI_LOG(nation_recno, "GOAL_END", "archetype=%s goal=%s target=%s%d result=%s years=%d",
		archetype_name(ai_archetype), goal_name(ai_goal), ai_goal_target ? "N" : "", ai_goal_target,
		result, (info.game_date - ai_goal_start_date) / 365);

	apply_goal_prefs(-1);

	ai_last_goal = ai_goal;
	ai_last_goal_success = strcmp(result, "success") == 0;

	ai_goal = AI_GOAL_NONE;
	ai_goal_target = 0;
	ai_goal_start_date = 0;
	ai_goal_end_date = 0;
	ai_goal_start_value = 0;
}
//---------- End of function Nation::end_goal --------//


//--------- Begin of function Nation::ai_goal_check_end --------//
//
// Check whether the current goal has been reached or failed.
//
// return: <int> 1 - the goal has ended, 0 - it goes on.
//
int Nation::ai_goal_check_end()
{
	int timeUp = info.game_date >= ai_goal_end_date;

	//--- the target kingdom does not exist any more ---//

	if( ai_goal_target && nation_array.is_deleted(ai_goal_target) )
	{
		end_goal( ai_goal == AI_GOAL_CONQUER || ai_goal == AI_GOAL_TOPPLE ? "success" : "target_gone" );
		return 1;
	}

	Nation* targetNation = ai_goal_target ? nation_array[ai_goal_target] : NULL;

	switch( ai_goal )
	{
		case AI_GOAL_EXPAND:
			if( all_population() >= ai_goal_start_value + MAX(30, MIN(ai_goal_start_value/2, 100)) )
			{
				end_goal("success");
				return 1;
			}
			break;

		case AI_GOAL_ARM:
			if( military_rank_rating() >= MIN(ai_goal_start_value + 25, 90) )
			{
				end_goal("success");
				return 1;
			}
			break;

		case AI_GOAL_CONQUER:
			if( targetNation->total_population <= ai_goal_start_value / 2 )
			{
				end_goal("success");
				return 1;
			}

			//--- the target has become too strong for us, or we have made a binding treaty with it ---//

			if( military_rank_rating() * 100 < targetNation->military_rank_rating() * 60 ||
				 (get_relation(ai_goal_target)->status == NATION_ALLIANCE) )
			{
				end_goal("fail");
				return 1;
			}
			break;

		case AI_GOAL_TRADE:
			if( trade_income() >= MAX(ai_goal_start_value * 3 / 2, ai_goal_start_value + 1500) )
			{
				end_goal("success");
				return 1;
			}
			break;

		case AI_GOAL_SECURE:
			if( all_population() < ai_goal_start_value * 3 / 4 )
			{
				end_goal("fail");
				return 1;
			}
			if( timeUp )
			{
				end_goal( all_population() >= ai_goal_start_value ? "success" : "fail" );
				return 1;
			}
			break;

		case AI_GOAL_TOPPLE:
			if( nation_array.max_overall_nation_recno != ai_goal_target &&
				 targetNation->overall_rank_rating() <= ai_goal_start_value - 10 )
			{
				end_goal("success");
				return 1;
			}
			break;
	}

	if( timeUp )
	{
		end_goal("timeout");
		return 1;
	}

	return 0;
}
//---------- End of function Nation::ai_goal_check_end --------//


//--------- Begin of function Nation::trade_income --------//
//
// Yearly income from selling goods and from exports.
//
int Nation::trade_income()
{
	return (int) ( income_365days(INCOME_SELL_GOODS) + income_365days(INCOME_EXPORTS) );
}
//---------- End of function Nation::trade_income --------//


//--------- Begin of function Nation::think_long_term_goal --------//
//
// Called every month. Checks the running goal and picks a new one when
// there is none.
//
void Nation::think_long_term_goal()
{
	if( ai_goal != AI_GOAL_NONE )
	{
		if( !ai_goal_check_end() )
		{
			//--- expanding: look for independent towns to capture more often ---//

			if( ai_goal == AI_GOAL_EXPAND )
				think_capture();

			return;
		}
	}

	//------- weight the goals by archetype and situation -------//

	int weightArray[MAX_AI_GOAL];
	int targetArray[MAX_AI_GOAL];

	memset( targetArray, 0, sizeof(targetArray) );

	for( int i=0 ; i<MAX_AI_GOAL ; i++ )
		weightArray[i] = goal_weight_array[(int)ai_archetype][i];

	//--- in the first two years every kingdom grows (traders may start trading) ---//

	if( info.game_date < info.game_start_date + 365*2 )
	{
		for( int i=0 ; i<MAX_AI_GOAL ; i++ )
		{
			if( i != AI_GOAL_EXPAND && i != AI_GOAL_TRADE )
				weightArray[i] = 0;
		}
	}

	//--- conquer: needs a kingdom we can beat ---//

	if( weightArray[AI_GOAL_CONQUER] )
	{
		targetArray[AI_GOAL_CONQUER] = think_goal_choose_conquer_target();

		if( !targetArray[AI_GOAL_CONQUER] )
		{
			weightArray[AI_GOAL_ARM] += weightArray[AI_GOAL_CONQUER];		// nobody we can beat: arm first
			weightArray[AI_GOAL_CONQUER] = 0;
		}
	}

	//--- topple: needs a leader clearly ahead of us ---//

	if( weightArray[AI_GOAL_TOPPLE] )
	{
		int leaderRecno = nation_array.max_overall_nation_recno;

		if( leaderRecno && leaderRecno != nation_recno &&
			 !nation_array.is_deleted(leaderRecno) &&
			 get_relation(leaderRecno)->has_contact &&
			 get_relation(leaderRecno)->status != NATION_ALLIANCE &&
			 nation_array[leaderRecno]->overall_rank_rating() > overall_rank_rating() + 10 )
		{
			targetArray[AI_GOAL_TOPPLE] = leaderRecno;
		}
		else
		{
			weightArray[AI_GOAL_TOPPLE] = 0;
		}
	}

	//--- after building up the army, use it ---//

	if( ai_last_goal == AI_GOAL_ARM && ai_last_goal_success )
		weightArray[AI_GOAL_CONQUER] *= 3;

	//--- don't repeat a goal that has just failed ---//

	if( ai_last_goal != AI_GOAL_NONE && !ai_last_goal_success )
		weightArray[(int)ai_last_goal] /= 3;

	//--- an army as strong as it gets can't be built up further ---//

	if( military_rank_rating() >= 85 )
		weightArray[AI_GOAL_ARM] = 0;

	//------- pick one -------//

	int totalWeight = 0;

	for( int i=0 ; i<MAX_AI_GOAL ; i++ )
		totalWeight += weightArray[i];

	int goal = AI_GOAL_EXPAND;

	if( totalWeight > 0 )
	{
		int pick = misc.random(totalWeight);

		for( int i=0 ; i<MAX_AI_GOAL ; i++ )
		{
			if( pick < weightArray[i] )
			{
				goal = i;
				break;
			}
			pick -= weightArray[i];
		}
	}

	//------- the value to measure progress -------//

	int target = targetArray[goal];
	int startValue = 0;

	switch( goal )
	{
		case AI_GOAL_EXPAND:		startValue = all_population(); break;
		case AI_GOAL_ARM:			startValue = military_rank_rating(); break;
		case AI_GOAL_CONQUER:	startValue = nation_array[target]->total_population; break;
		case AI_GOAL_TRADE:		startValue = trade_income(); break;
		case AI_GOAL_SECURE:		startValue = all_population(); break;
		case AI_GOAL_TOPPLE:		startValue = nation_array[target]->overall_rank_rating(); break;
	}

	int years = goal_years_array[goal] + misc.random(2);

	start_goal(goal, target, years, startValue);
}
//---------- End of function Nation::think_long_term_goal --------//
