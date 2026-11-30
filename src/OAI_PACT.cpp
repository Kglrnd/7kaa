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

//Filename    : OAI_PACT.cpp
//Description : AI functions on timed treaties, offensive pacts and calls to arms

#include <ONATION.h>
#include <OTALKRES.h>
#include <OINFO.h>

//----- Begin of function Nation::ai_treaty_years -----//
//
// The more we trust a nation, the longer the treaty we propose.
//
int Nation::ai_treaty_years(int withNationRecno)
{
	int trust = get_relation(withNationRecno)->ai_relation_level
					- nation_array[withNationRecno]->treaty_distrust();

	if( trust > 70 && pref_allying_tendency > 50 )
		return TREATY_YEARS_LONG;

	if( trust > 45 )
		return TREATY_YEARS_MEDIUM;

	return TREATY_YEARS_SHORT;
}
//------ End of function Nation::ai_treaty_years ------//


//----- Begin of function Nation::defensive_allies_military -----//
//
// The military strength of the defensive allies of the given nation that
// would be called to arms if we attacked it.
//
int Nation::defensive_allies_military(int nationRecno)
{
	Nation* targetNation = nation_array[nationRecno];
	int     totalMilitary = 0;

	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno || i==nationRecno )
			continue;

		if( targetNation->get_relation_status(i) != NATION_ALLIANCE || !targetNation->is_treaty_binding(i) )
			continue;

		if( get_relation_status(i) == NATION_HOSTILE )		// already fighting us anyway
			continue;

		totalMilitary += nation_array[i]->military_rank_rating();
	}

	return totalMilitary;
}
//------ End of function Nation::defensive_allies_military ------//


//----- Begin of function Nation::think_propose_offensive_pact -----//
//
// If an enemy (or the target of our attack plan) is too strong for us
// alone, look for a partner to attack it together.
//
int Nation::think_propose_offensive_pact()
{
	//--- in the beginning all kingdoms look alike, wait until the powers have settled ---//

	if( info.game_date < info.game_start_date + 365 * 2 )
		return 0;

	//------- find the strongest nation we fight or plan to attack -------//

	int targetNationRecno = 0, targetMilitary = 0;

	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno )
			continue;

		NationRelation* nationRelation = get_relation(i);

		if( nationRelation->status != NATION_HOSTILE && !nationRelation->ai_secret_attack &&
			 !ai_goal_is_target(i) )
		{
			continue;
		}

		//--- an honest kingdom does not plan a war against a nation it has a running treaty with ---//

		if( is_treaty_binding(i) && pref_honesty >= 30 )
			continue;

		int military = nation_array[i]->military_rank_rating();

		if( military > targetMilitary )
		{
			targetMilitary = military;
			targetNationRecno = i;
		}
	}

	if( !targetNationRecno )
		return 0;

	//--- only look for help if the target is too strong for us alone (toppling the leader always needs allies) ---//

	if( targetMilitary * 100 < military_rank_rating() * (110 + pref_military_courage/2) &&		// 110% to 160% of our military
		 !(ai_goal == AI_GOAL_TOPPLE && ai_goal_target == targetNationRecno) )
	{
		return 0;
	}

	//------------- find the best partner -------------//

	int bestRating = 0, bestNationRecno = 0;

	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno || i==targetNationRecno )
			continue;

		Nation* nationPtr = nation_array[i];

		if( !get_relation(i)->has_contact )
			continue;

		if( !talk_res.can_send_msg(i, nation_recno, TALK_PROPOSE_OFFENSIVE_PACT) ||
			 !talk_res.is_offensive_pact_target(nation_recno, i, targetNationRecno) ||
			 !should_diplomacy_retry(TALK_PROPOSE_OFFENSIVE_PACT, i) )
		{
			continue;
		}

		NationRelation* partnerTargetRelation = nationPtr->get_relation(targetNationRecno);

		if( partnerTargetRelation->status == NATION_ALLIANCE )		// it won't attack its own ally
			continue;

		if( partnerTargetRelation->status != NATION_HOSTILE && partnerTargetRelation->ai_relation_level >= 40 )		// it has no reason to fight the target
			continue;

		int curRating = nationPtr->military_rank_rating()
							 + (50 - partnerTargetRelation->ai_relation_level)
							 + (get_relation(i)->ai_relation_level - 50) / 2;

		if( partnerTargetRelation->status == NATION_HOSTILE )		// already fighting the target
			curRating += 40;

		if( curRating > bestRating )
		{
			bestRating = curRating;
			bestNationRecno = i;
		}
	}

	if( !bestNationRecno )
		return 0;

	int pactYears = targetMilitary > military_rank_rating() * 3 / 2 ? TREATY_YEARS_MEDIUM : TREATY_YEARS_SHORT;

	talk_res.ai_send_talk_msg(bestNationRecno, nation_recno, TALK_PROPOSE_OFFENSIVE_PACT, targetNationRecno, pactYears);

	return 1;
}
//------ End of function Nation::think_propose_offensive_pact ------//


//----- Begin of function Nation::consider_offensive_pact -----//
//
// talkMsg->talk_para1 - the target nation
// talkMsg->talk_para2 - duration of the pact in years
//
int Nation::consider_offensive_pact(TalkMsg* talkMsg)
{
	int     targetNationRecno = talkMsg->talk_para1;
	Nation* targetNation = nation_array[targetNationRecno];
	Nation* fromNation   = nation_array[talkMsg->from_nation_recno];

	NationRelation* targetRelation = get_relation(targetNationRecno);

	//--- never against our own ally, and an honest kingdom keeps its running pacts ---//

	if( targetRelation->status == NATION_ALLIANCE )
		return 0;

	if( is_treaty_binding(targetNationRecno) && pref_honesty >= 40 )
		return 0;

	//--- in the beginning all kingdoms look alike, wait until the powers have settled ---//

	if( info.game_date < info.game_start_date + 365 * 2 )
		return 0;

	//--- we must have a reason to fight the target ---//

	if( targetRelation->status != NATION_HOSTILE && targetRelation->ai_relation_level >= 40 )
		return 0;

	//------------------------------------------//

	int rating = 50 - targetRelation->ai_relation_level;		// how much we dislike the target

	if( targetRelation->status == NATION_HOSTILE )		// we are fighting it already
		rating += 40;

	//--- together we must be clearly stronger than the target ---//

	int combinedMilitary = military_rank_rating() + fromNation->military_rank_rating();

	rating += (combinedMilitary - targetNation->military_rank_rating() * 3 / 2) / 2;

	//--- cut the leading kingdom down (balance of power) ---//

	if( targetNationRecno == nation_array.max_overall_nation_recno )
		rating += 20;

	//--- how much we like and trust the proposer ---//

	rating += (get_relation(talkMsg->from_nation_recno)->ai_relation_level - 50) / 2;
	rating -= fromNation->treaty_distrust() / 2;

	//--- costs: other wars, peacefulness, trade with the target, breaking a pact with it ---//

	if( targetRelation->status != NATION_HOSTILE )
		rating -= total_enemy_military() / 2;

	rating -= pref_peacefulness / 3;
	rating -= trade_rating(targetNationRecno) / 2;

	if( is_treaty_binding(targetNationRecno) )
		rating -= 30;

	return rating > 0;
}
//------ End of function Nation::consider_offensive_pact ------//


//----- Begin of function Nation::consider_call_to_arms -----//
//
// Our defensive ally has been attacked and calls us to arms.
// Refusing breaks the alliance and costs reputation and trust.
//
// talkMsg->talk_para1 - the nation that attacked our ally
//
int Nation::consider_call_to_arms(TalkMsg* talkMsg)
{
	int     aggressorNationRecno = talkMsg->talk_para1;
	Nation* aggressorNation = nation_array[aggressorNationRecno];
	Nation* allyNation      = nation_array[talkMsg->from_nation_recno];

	//--- the duty to help, and the price of refusing ---//

	int rating = 30 + pref_honesty/2;		// 30 to 80

	rating += (get_relation(talkMsg->from_nation_recno)->ai_relation_level - 50) / 2;

	//--- can we and our ally stand against the aggressor? ---//

	rating += (military_rank_rating() + allyNation->military_rank_rating()
				  - aggressorNation->military_rank_rating()) / 2;

	//--- costs: our other wars, peacefulness, ties with the aggressor ---//

	rating -= total_enemy_military() / 2;
	rating -= pref_peacefulness / 4;
	rating -= trade_rating(aggressorNationRecno) / 3;

	int aggressorStatus = get_relation_status(aggressorNationRecno);

	if( aggressorStatus == NATION_ALLIANCE )
		rating -= 60;		// we would have to abandon another ally

	else if( is_treaty_binding(aggressorNationRecno) )
		rating -= 30;		// we would break our non-aggression pact with the aggressor

	return rating > 0;
}
//------ End of function Nation::consider_call_to_arms ------//
