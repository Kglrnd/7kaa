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

//Filename    : ONATIONT.cpp
//Description : Timed treaties and pacts between nations
//
// - A friendly treaty is a non-aggression pact that runs for a number of
//   years (treaty_expiry_date).
// - An alliance treaty is a defensive alliance that runs for a number of
//   years: when an ally is attacked, it calls us to arms against the
//   aggressor. Refusing is a breach of the treaty.
// - An offensive pact (offensive_pact_target) binds two nations to fight a
//   common target together for a number of years. Making a separate peace
//   with the target is a breach of the pact.
//
// Treaties may be broken at any time, but a breach costs reputation and
// makes all kingdoms distrust the breaker for years (treaty_distrust()).

#include <ONATION.h>
#include <ONEWS.h>
#include <OTALKRES.h>
#include <OINFO.h>
#include <OUNIT.h>
#include <AiLog.h>

//------- Begin of function NationBase::is_treaty_binding -------//
//
// Whether we have a running non-aggression pact or defensive alliance
// with the given nation.
//
int NationBase::is_treaty_binding(int nationRecno)
{
	NationRelation* nationRelation = get_relation(nationRecno);

	return nationRelation->status >= NATION_FRIENDLY &&
			 nationRelation->treaty_expiry_date > info.game_date;
}
//------- End of function NationBase::is_treaty_binding -------//


//------- Begin of function NationBase::has_offensive_pact -------//
//
// Whether we have a running offensive pact with the given nation.
//
// [int] targetNationRecno - if given, only an offensive pact against
//                           this nation counts.
//
int NationBase::has_offensive_pact(int nationRecno, int targetNationRecno)
{
	NationRelation* nationRelation = get_relation(nationRecno);

	if( !nationRelation->offensive_pact_target ||
		 nationRelation->offensive_pact_expiry_date <= info.game_date )
	{
		return 0;
	}

	return !targetNationRecno || nationRelation->offensive_pact_target == targetNationRecno;
}
//------- End of function NationBase::has_offensive_pact -------//


//------- Begin of function NationBase::has_treaty_with -------//
//
// Whether we have any treaty with the nation: a non-aggression pact, a
// defensive alliance or an offensive pact. A treaty is never broken as
// a side effect of honouring another one.
//
int NationBase::has_treaty_with(int nationRecno)
{
	return get_relation_status(nationRecno) >= NATION_FRIENDLY || has_offensive_pact(nationRecno);
}
//------- End of function NationBase::has_treaty_with -------//


//------- Begin of function NationBase::is_call_to_arms_due -------//
//
// Whether our defensive ally can call us to arms against the aggressor.
//
// Existing treaties take precedence: if we have a treaty with the
// aggressor (for example both are our allies), we stay neutral.
//
int NationBase::is_call_to_arms_due(int allyNationRecno, int aggressorNationRecno)
{
	if( nation_array.is_deleted(allyNationRecno) || nation_array.is_deleted(aggressorNationRecno) )
		return 0;

	if( allyNationRecno == nation_recno || aggressorNationRecno == nation_recno )
		return 0;

	if( get_relation_status(allyNationRecno) != NATION_ALLIANCE || !is_treaty_binding(allyNationRecno) )
		return 0;

	if( nation_array[allyNationRecno]->get_relation_status(aggressorNationRecno) != NATION_HOSTILE )		// the ally is no longer at war
		return 0;

	if( get_relation_status(aggressorNationRecno) == NATION_HOSTILE )		// already fighting the aggressor
		return 0;

	return !has_treaty_with(aggressorNationRecno);
}
//------- End of function NationBase::is_call_to_arms_due -------//


//------- Begin of function NationBase::is_allied_with_enemy_of -------//
//
// Whether one of our defensive allies is at war with the nation. We
// cannot then form a defensive alliance with that nation: no kingdom is
// allied with both sides of a war.
//
int NationBase::is_allied_with_enemy_of(int nationRecno)
{
	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno || i==nationRecno )
			continue;

		if( get_relation_status(i) == NATION_ALLIANCE &&
			 nation_array[i]->get_relation_status(nationRecno) == NATION_HOSTILE )
		{
			return 1;
		}
	}

	return 0;
}
//------- End of function NationBase::is_allied_with_enemy_of -------//


//------- Begin of function NationBase::treaty_distrust -------//
//
// How much other kingdoms distrust this one because of broken treaties.
// Every breach adds 25, the distrust fades out over ten years after the
// last breach.
//
// return: <int> 0 to 100
//
int NationBase::treaty_distrust()
{
	if( !treaty_breach_count )
		return 0;

	int fadeDays = 3650 - (info.game_date - last_treaty_breach_date);

	if( fadeDays <= 0 )
		return 0;

	int distrust = treaty_breach_count * 25 * fadeDays / 3650;

	return MIN(distrust, 100);
}
//------- End of function NationBase::treaty_distrust -------//


//------- Begin of function NationBase::form_offensive_pact -------//
//
// Form an offensive pact with the given nation against the target
// nation. Both nations go to war with the target.
//
void NationBase::form_offensive_pact(int nationRecno, int targetNationRecno, int pactYears)
{
	err_when( nationRecno == nation_recno || targetNationRecno == nation_recno || targetNationRecno == nationRecno );

	if( nation_array.is_deleted(nationRecno) || nation_array.is_deleted(targetNationRecno) )
		return;

	Nation* withNation = nation_array[nationRecno];
	int     expiryDate = info.game_date + pactYears * 365;

	NationRelation* ourRelation   = get_relation(nationRecno);
	NationRelation* theirRelation = withNation->get_relation(nation_recno);

	ourRelation->offensive_pact_target = targetNationRecno;
	ourRelation->offensive_pact_expiry_date = expiryDate;

	theirRelation->offensive_pact_target = targetNationRecno;
	theirRelation->offensive_pact_expiry_date = expiryDate;

	AI_LOG(nation_recno, "PACT", "with=N%d target=N%d years=%d", nationRecno, targetNationRecno, pactYears);

	//------ both nations go to war with the target ------//

	join_war_against(targetNationRecno);

	if( !nation_array.is_deleted(nationRecno) )
		withNation->join_war_against(targetNationRecno);
}
//------- End of function NationBase::form_offensive_pact -------//


//------- Begin of function NationBase::end_offensive_pact -------//
//
void NationBase::end_offensive_pact(int nationRecno)
{
	NationRelation* ourRelation = get_relation(nationRecno);

	if( !ourRelation->offensive_pact_target )
		return;

	AI_LOG(nation_recno, "PACT_END", "with=N%d target=N%d", nationRecno, ourRelation->offensive_pact_target);

	ourRelation->offensive_pact_target = 0;
	ourRelation->offensive_pact_expiry_date = 0;

	if( !nation_array.is_deleted(nationRecno) )
	{
		NationRelation* theirRelation = nation_array[nationRecno]->get_relation(nation_recno);

		theirRelation->offensive_pact_target = 0;
		theirRelation->offensive_pact_expiry_date = 0;
	}
}
//------- End of function NationBase::end_offensive_pact -------//


//------- Begin of function NationBase::breach_treaty -------//
//
// This nation breaks a treaty or pact with the victim nation.
//
// <int> victimNationRecno - the nation the treaty was with
// <int> breachType        - BREACH_???
//
void NationBase::breach_treaty(int victimNationRecno, int breachType)
{
	treaty_breach_count++;
	last_treaty_breach_date = info.game_date;

	//------- lose reputation, at least 10 points -------//

	float repLoss = 10;

	if( reputation > 0 )
		repLoss += reputation * 30 / 100;

	change_reputation( -repLoss );

	//----- all kingdoms think worse of us, the victim most of all -----//

	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno )
			continue;

		nation_array[i]->change_ai_relation_level( nation_recno, i==victimNationRecno ? -40 : -10 );
	}

	AI_LOG(nation_recno, "BREACH", "victim=N%d type=%d count=%d", victimNationRecno, breachType, treaty_breach_count);
}
//------- End of function NationBase::breach_treaty -------//


//------- Begin of function NationBase::process_treaties -------//
//
// Called every day: end expired treaties and pacts.
//
void NationBase::process_treaties()
{
	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno )
			continue;

		NationRelation* nationRelation = get_relation(i);

		//------ the treaty has run out ------//

		if( i > nation_recno &&		// each pair is handled once
			 nationRelation->status >= NATION_FRIENDLY &&
			 nationRelation->treaty_expiry_date &&
			 nationRelation->treaty_expiry_date <= info.game_date )
		{
			AI_LOG(nation_recno, "TREATY_EXPIRED", "with=N%d type=%s", i,
				nationRelation->status==NATION_ALLIANCE ? "defensive_alliance" : "non_aggression");

			if( nation_recno == nation_array.player_recno || i == nation_array.player_recno )
				news_array.treaty_expired( nation_recno == nation_array.player_recno ? i : nation_recno,
					nationRelation->status );

			end_treaty(i, NATION_NEUTRAL, 0);		// 0 - not a breach
		}

		//------ the offensive pact has run out or its target is gone ------//

		if( nationRelation->offensive_pact_target &&
			 ( nationRelation->offensive_pact_expiry_date <= info.game_date ||
				nation_array.is_deleted(nationRelation->offensive_pact_target) ) )
		{
			end_offensive_pact(i);
		}
	}
}
//------- End of function NationBase::process_treaties -------//


//------- Begin of function NationBase::start_war_by_aggressor -------//
//
// Called on the nation that is attacked when the aggressor starts a war
// with it (by declaring war or attacking without declaration).
//
void NationBase::start_war_by_aggressor(int aggressorNationRecno)
{
	if( nation_array.is_deleted(aggressorNationRecno) )
		return;

	//--- an aggressor that has a running pact with us breaks it ---//

	if( has_offensive_pact(aggressorNationRecno) )
	{
		nation_array[aggressorNationRecno]->breach_treaty(nation_recno, BREACH_ATTACK);
		end_offensive_pact(aggressorNationRecno);
	}

	call_allies_to_arms(aggressorNationRecno);
}
//------- End of function NationBase::start_war_by_aggressor -------//


//------- Begin of function NationBase::call_allies_to_arms -------//
//
// Ask all our defensive allies to join the war against the aggressor.
//
void NationBase::call_allies_to_arms(int aggressorNationRecno)
{
	for( int i=nation_array.size() ; i>0 ; i-- )
	{
		if( nation_array.is_deleted(i) || i==nation_recno || i==aggressorNationRecno )
			continue;

		if( !nation_array[i]->is_call_to_arms_due(nation_recno, aggressorNationRecno) )		// not our ally, or it has a treaty with the aggressor
			continue;

		TalkMsg talkMsg;

		memset(&talkMsg, 0, sizeof(TalkMsg));

		talkMsg.from_nation_recno = (char) nation_recno;
		talkMsg.to_nation_recno   = (char) i;
		talkMsg.talk_id           = TALK_CALL_TO_ARMS;
		talkMsg.talk_para1        = aggressorNationRecno;

		talk_res.send_talk_msg( &talkMsg, COMMAND_AUTO );
	}
}
//------- End of function NationBase::call_allies_to_arms -------//


//------- Begin of function NationBase::join_war_against -------//
//
// Go to war with the target nation.
//
// <int> targetNationRecno - the nation to go to war with
// [int] defensiveHelp     - 1 if we help a defensive ally: this is not an
//                           aggression and does not call the target's
//                           allies to arms (default: 0)
//
// A treaty with the target is never broken here: the rules for calls to
// arms and pacts make sure there is none.
//
void NationBase::join_war_against(int targetNationRecno, int defensiveHelp)
{
	if( nation_array.is_deleted(targetNationRecno) || targetNationRecno == nation_recno )
		return;

	if( get_relation_status(targetNationRecno) == NATION_HOSTILE )
		return;

	if( has_treaty_with(targetNationRecno) )
		return;

	//--------- declare war ---------//

	TalkMsg declareWarMsg;

	memset(&declareWarMsg, 0, sizeof(TalkMsg));

	declareWarMsg.from_nation_recno = (char) nation_recno;
	declareWarMsg.to_nation_recno   = (char) targetNationRecno;
	declareWarMsg.talk_id           = TALK_DECLARE_WAR;
	declareWarMsg.talk_para1        = defensiveHelp ? 1 : 0;

	talk_res.send_talk_msg( &declareWarMsg, COMMAND_AUTO );
}
//------- End of function NationBase::join_war_against -------//


//------- Begin of function NationBase::punish_assassination -------//
//
// One of our spies assassinated (or was caught trying to assassinate) a
// commander of a kingdom we have a treaty with. The treaty is void, it
// counts as a breach, and for a killed commander we pay compensation.
//
// <int> victimNationRecno - the treaty partner
// <int> targetRankId      - RANK_GENERAL or RANK_KING
// <int> succeeded         - whether the commander was killed
//
void NationBase::punish_assassination(int victimNationRecno, int targetRankId, int succeeded)
{
	if( nation_array.is_deleted(victimNationRecno) || !has_treaty_with(victimNationRecno) )
		return;

	Nation* victimNation = nation_array[victimNationRecno];

	//------- pay compensation for a killed commander -------//

	int compensation = 0;

	if( succeeded )
	{
		compensation = targetRankId == RANK_KING ? ASSASSINATION_COMPENSATION_KING : ASSASSINATION_COMPENSATION_GENERAL;

		if( compensation > cash )		// pay what we have
			compensation = cash > 0 ? (int) cash : 0;

		if( compensation > 0 )
		{
			add_expense( EXPENSE_TRIBUTE, (float) compensation );
			victimNation->add_income( INCOME_TRIBUTE, (float) compensation );
		}
	}

	AI_LOG(nation_recno, "ASSASSINATION", "victim=N%d rank=%d killed=%d compensation=%d",
		victimNationRecno, targetRankId, succeeded, compensation);

	//------- news for the player -------//

	if( nation_recno == nation_array.player_recno || victimNationRecno == nation_array.player_recno )
	{
		news_array.assassination_treaty_breach( nation_recno == nation_array.player_recno ? victimNationRecno : nation_recno,
			nation_recno == nation_array.player_recno, succeeded, compensation );
	}

	//------- the treaty is void -------//

	breach_treaty(victimNationRecno, BREACH_ASSASSINATION);

	end_offensive_pact(victimNationRecno);

	if( get_relation_status(victimNationRecno) >= NATION_FRIENDLY )
		end_treaty(victimNationRecno, NATION_NEUTRAL, 0);		// 0 - the breach has been counted already
}
//------- End of function NationBase::punish_assassination -------//
