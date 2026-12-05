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

//Filename    : CmdLine.h
//Description : Command line processing

#ifndef __CMDLINE_H
#define __CMDLINE_H

enum StartupMode
{
	STARTUP_NORMAL,
	STARTUP_MULTI_PLAYER,
	STARTUP_TEST,
	STARTUP_DEMO,
	STARTUP_DUEL,
	STARTUP_MAPSCAN,
	STARTUP_LOAD,
};

struct CmdLine
{
	int		enable_audio;
	int		enable_if;
	int		game_speed;
	int		rnd;
	int		max_years;	// end a -demo game after this many years (0 = no limit)
	const char	*ai_log_path;
	const char	*balance_path;	// balance file, default balance.txt in the game data directory
	int		demo_aggressiveness;	// AI aggressiveness in a -demo game (0 = keep setting)
	enum { DUEL_MONSTER_BASE = 100 };	// -duel: a race of 101 to 113 is the monster 1 to 13
	int		duel_race[2];		// -duel: race ids of the two armies
	int		duel_count;			// -duel: soldiers per army
	int		duel_combat_level;	// -duel: combat level of the soldiers
	int		duel_count_b;		// -duel: soldiers of the second army (default: duel_count)
	int		duel_combat_level_b;	// -duel: combat level of the second army (default: duel_combat_level)
	int		demo_nation_count;	// number of kingdoms in a -demo game (0 = default)
	int		save_test_days;		// -savetest: save the game this many days after the start (0 = no)
	int		save_test_pending;	// the save of -savetest is done at the start of the next frame
	int		shot_days;			// -shot: take a screenshot this many days after the start and quit (0 = no)
	int		shot_pending;		// the screenshot of -shot is taken at the start of the next frame
	const char	*load_path;		// -load: saved game to load and continue
	int		resave;				// -resave: save the loaded game again at once to RESAVE.SAV (save/load test)
	StartupMode	startup_mode;
	char		*join_host;

	CmdLine();
	~CmdLine();

	int init(int argc, char **argv);
};

//-----------------------------------------------//

extern CmdLine cmd_line;

#endif
