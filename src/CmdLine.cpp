/*
 * Seven Kingdoms: Ancient Adversaries
 *
 * Copyright 2018 Jesse Allen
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

//Filename    : CmdLine.cpp
//Description : Command line processing

#include <CmdLine.h>
#include <stdio.h>
#include <AiLog.h>
#include <ConfigAdv.h>
#include <OCONFIG.h>
#include <OSYS.h>
#include <gettext.h>

CmdLine::CmdLine()
{
	enable_audio = 1;
	enable_if = 1;
	rnd = 0;
	max_years = 0;
	shot_days = 0;
	shot_pending = 0;
	ai_log_path = NULL;
	balance_path = NULL;
	demo_nation_count = 0;
	save_test_days = 0;
	save_test_pending = 0;
	load_path = NULL;
	resave = 0;
	duel_race[0] = duel_race[1] = 0;
	duel_count = 0;
	duel_combat_level = 0;
	duel_count_b = 0;
	duel_combat_level_b = 0;
	demo_aggressiveness = 0;
	game_speed = -1;
	startup_mode = STARTUP_NORMAL;
	join_host = NULL;
}

CmdLine::~CmdLine()
{
}

static int have_arg(int i, int argc, const char *option)
{
	if( i >= argc - 1 )
	{
		sys.show_error_dialog(_("The command line option %s requires an argument."), option);
		return 0;
	}
	return 1;
}

static int set_startup_mode(StartupMode mode)
{
	if( cmd_line.startup_mode != STARTUP_NORMAL )
	{
		sys.show_error_dialog(_("Multiple startup mode options present on the command line."));
		return 0;
	}
	cmd_line.startup_mode = mode;
	return 1;
}

// Command line paramters:
// -demo
//   Start a new game in observer mode
// -host
//   Begin the program by hosting a multiplayer match
// -join <named or ip address>
//   Begin the program by attempting to connect to the specified address.
// -name <player name>
//   Set the name you wish to be known as.
// -speed <game speed>
//   Set the initial game speed (not for multiplayer, 99 = as fast as possible)
// -ailog <file>
//   Write a log of AI decisions to <file>
// -years <n>
//   End a -demo game after <n> game years
// -nations <n>
//   Number of AI kingdoms in a -demo game (2 to 7)
// -duel <raceA>,<raceB>,<count>,<combat level>[,<count B>,<combat level B>]
//   Fight two armies of soldiers of the two races (race ids 1-10, 101-113 = monsters) without
//   anything else, log the result with -ailog and quit (for balancing)
// -mapscan <map id>
//   Create the single player map of <map id> with the saved game settings,
//   log where the player starts (island size, villages, monsters) with
//   -ailog and quit
// -balance <file>
//   Read the race balance values from <file> instead of balance.txt
// -load <file>
//   Load the saved game <file> (a name in the saved game directory or a
//   full path) and continue it; with -noif without display and sound,
//   -years ends it after <n> years since its start
// -savetest <days>
//   Save a -demo game <days> after its start to SAVETEST.SAV in the saved
//   game directory and continue (for testing saving and loading)
// -resave
//   With -load: save the loaded game again before the first frame to
//   RESAVE.SAV, it should be identical to the loaded file
// -fps
//   Show the frames per second in the game view
// -shot <days>
//   Take a screenshot (7Knn.BMP in the config directory) <days> after the
//   start of a -demo game and quit (to look at the screen in tests)
// -cfg <name>=<value>
//   Set an option of config.txt, overriding the file
// -aggr <n>
//   AI aggressiveness in a -demo game: 1 low, 2 moderate, 3 high, 4 very high
int CmdLine::init(int argc, char **argv)
{
	const char *lobbyJoinOption = "-join";
	const char *lobbyHostOption = "-host";
	const char *lobbyNameOption = "-name";
	const char *demoOption = "-demo";
	const char *noAudioOption = "-noaudio";
	const char *noIfOption = "-noif";
	const char *rndOption = "-rnd";
	const char *speedOption = "-speed";
	const char *windowOption = "-win";
	const char *aiLogOption = "-ailog";
	const char *yearsOption = "-years";
	const char *nationsOption = "-nations";
	const char *cfgOption = "-cfg";
	const char *aggrOption = "-aggr";
	const char *duelOption = "-duel";
	const char *balanceOption = "-balance";
	const char *mapScanOption = "-mapscan";
	const char *fpsOption = "-fps";
	const char *loadOption = "-load";
	const char *saveTestOption = "-savetest";
	const char *resaveOption = "-resave";
	const char *shotOption = "-shot";

	//--- find -demo -noif first, so errors in any option never open a dialog without display ---//

	int hasDemo = 0, hasNoIf = 0;
	for( int i = 1; i < argc; i++ )
	{
		if( !strcmp(argv[i], demoOption) || !strcmp(argv[i], duelOption) || !strcmp(argv[i], mapScanOption) ||
			 !strcmp(argv[i], loadOption) )
			hasDemo = 1;
		else if( !strcmp(argv[i], noIfOption) )
			hasNoIf = 1;
	}
	if( hasDemo && hasNoIf )
	{
		enable_audio = 0;
		enable_if = 0;
	}
	for( int i = 1; i < argc; i++ )
	{
		if( !strcmp(argv[i], lobbyJoinOption) )
		{
			if( !have_arg(i, argc, lobbyJoinOption) )
				return 0;
			set_startup_mode(STARTUP_MULTI_PLAYER);
			join_host = argv[++i];
		}
		else if( !strcmp(argv[i], lobbyHostOption) )
		{
			set_startup_mode(STARTUP_MULTI_PLAYER);
		}
		else if( !strcmp(argv[i], lobbyNameOption) )
		{
			if( !have_arg(i, argc, lobbyNameOption) )
				return 0;
			strncpy(config.player_name, argv[++i], HUMAN_NAME_LEN);
			config.player_name[HUMAN_NAME_LEN] = 0;
		}
		else if( !strcmp(argv[i], demoOption) )
		{
			set_startup_mode(STARTUP_DEMO);
		}
		else if( !strcmp(argv[i], noAudioOption) )
		{
			enable_audio = 0;
		}
		else if( !strcmp(argv[i], fpsOption) )
		{
			sys.disp_fps_flag = 1;		// show the frames per second in the game view
		}
		else if( !strcmp(argv[i], loadOption) )
		{
			if( !have_arg(i, argc, loadOption) )
				return 0;
			if( !set_startup_mode(STARTUP_LOAD) )
				return 0;
			load_path = argv[++i];
		}
		else if( !strcmp(argv[i], resaveOption) )
		{
			resave = 1;
		}
		else if( !strcmp(argv[i], saveTestOption) )
		{
			if( !have_arg(i, argc, saveTestOption) )
				return 0;
			save_test_days = atoi(argv[++i]);
			if( save_test_days < 1 )
			{
				sys.show_error_dialog(_("The option %s needs a number of days of at least 1."), saveTestOption);
				return 0;
			}
		}
		else if( !strcmp(argv[i], noIfOption) )
		{
			if( cmd_line.startup_mode == STARTUP_DEMO || cmd_line.startup_mode == STARTUP_LOAD )
			{
				enable_audio = 0;
				enable_if = 0;
			}
		}
		else if( !strcmp(argv[i], rndOption) )
		{
			if( !have_arg(i, argc, rndOption) )
				return 0;
			rnd = atoi(argv[++i]);
		}
		else if( !strcmp(argv[i], speedOption) )
		{
			if( !have_arg(i, argc, speedOption) )
				return 0;
			game_speed = atoi(argv[++i]);
		}
		else if( !strcmp(argv[i], windowOption) )
		{
			config_adv.vga_full_screen = 0;
		}
		else if( !strcmp(argv[i], aiLogOption) )
		{
			if( !have_arg(i, argc, aiLogOption) )
				return 0;
			ai_log_path = argv[++i];
			if( !ai_log.open(ai_log_path) )
			{
				sys.show_error_dialog(_("Cannot open the AI log file %s."), ai_log_path);
				return 0;
			}
		}
		else if( !strcmp(argv[i], yearsOption) )
		{
			if( !have_arg(i, argc, yearsOption) )
				return 0;
			max_years = atoi(argv[++i]);
		}
		else if( !strcmp(argv[i], duelOption) )
		{
			if( !have_arg(i, argc, duelOption) )
				return 0;
			int n = sscanf(argv[++i], "%d,%d,%d,%d,%d,%d", &duel_race[0], &duel_race[1], &duel_count, &duel_combat_level,
								&duel_count_b, &duel_combat_level_b);
			if( n == 4 )
			{
				duel_count_b = duel_count;
				duel_combat_level_b = duel_combat_level;
			}
			if( (n != 4 && n != 6) ||
				 duel_race[0] < 1 || (duel_race[0] > MAX_RACE && (duel_race[0] <= DUEL_MONSTER_BASE || duel_race[0] > DUEL_MONSTER_BASE+13)) ||
				 duel_race[1] < 1 || (duel_race[1] > MAX_RACE && (duel_race[1] <= DUEL_MONSTER_BASE || duel_race[1] > DUEL_MONSTER_BASE+13)) ||
				 duel_count < 1 || duel_count > 50 || duel_combat_level < 1 || duel_combat_level > 100 ||
				 duel_count_b < 1 || duel_count_b > 50 || duel_combat_level_b < 1 || duel_combat_level_b > 100 )
			{
				sys.show_error_dialog(_("The option %s needs <race>,<race>,<count 1-50>,<combat level 1-100>."), duelOption);
				return 0;
			}
			if( !set_startup_mode(STARTUP_DUEL) )
				return 0;
		}
		else if( !strcmp(argv[i], mapScanOption) )
		{
			if( !have_arg(i, argc, mapScanOption) )
				return 0;
			rnd = atoi(argv[++i]);
			if( !set_startup_mode(STARTUP_MAPSCAN) )
				return 0;
		}
		else if( !strcmp(argv[i], balanceOption) )
		{
			if( !have_arg(i, argc, balanceOption) )
				return 0;
			balance_path = argv[++i];
		}
		else if( !strcmp(argv[i], cfgOption) )
		{
			if( !have_arg(i, argc, cfgOption) )
				return 0;
			char setting[200];
			strncpy(setting, argv[++i], sizeof(setting)-1);
			setting[sizeof(setting)-1] = 0;
			char *value = strchr(setting, '=');
			if( value )
				*value++ = 0;
			if( !value || !config_adv.set(setting, value) )
			{
				sys.show_error_dialog(_("Invalid setting for %s: %s"), cfgOption, argv[i]);
				return 0;
			}
		}
		else if( !strcmp(argv[i], aggrOption) )
		{
			if( !have_arg(i, argc, aggrOption) )
				return 0;
			int aggr = atoi(argv[++i]);
			if( aggr < OPTION_LOW || aggr > OPTION_VERY_HIGH )
			{
				sys.show_error_dialog(_("The option %s needs a number from 1 to 4."), aggrOption);
				return 0;
			}
			demo_aggressiveness = aggr;
		}
		else if( !strcmp(argv[i], shotOption) )
		{
			if( !have_arg(i, argc, shotOption) )
				return 0;
			shot_days = atoi(argv[++i]);
		}
		else if( !strcmp(argv[i], nationsOption) )
		{
			if( !have_arg(i, argc, nationsOption) )
				return 0;
			demo_nation_count = atoi(argv[++i]);
			if( demo_nation_count < 2 || demo_nation_count > MAX_NATION )
			{
				sys.show_error_dialog(_("The option %s needs a number from 2 to %d."), nationsOption, MAX_NATION);
				return 0;
			}
		}
	}
	return 1;
}
