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

//Filename    : AiLog.h
//Description : Log of AI decisions for analysing and tuning the AI.
//
// Enabled with the command line option "-ailog <file>". Every line is
// tab separated:
//
//   <yyyy-mm-dd> <tab> <nation> <tab> <EVENT> <tab> key=value key=value ...
//
// <nation> is "N<recno>" or "-" for events not bound to a nation.

#ifndef __AILOG_H
#define __AILOG_H

#include <stdio.h>

class AiLog
{
public:
	AiLog();
	~AiLog();

	int	open(const char *path);
	void	close();
	int	is_enabled() const { return fp != NULL; }

	void	event(int nationRecno, const char *eventName, const char *format, ...)
#ifdef __GNUC__
		__attribute__((format(printf, 4, 5)))
#endif
		;

	void	game_start();
	void	yearly_snapshot();
	void	game_summary(int winNationRecno, const char *reason);

	static const char *relation_name(int status);
	static const char *talk_name(int talkId);

private:
	FILE	*fp;
	int	summary_written;
};

extern AiLog ai_log;

// Cheap check so the formatting work is skipped when logging is off.
#define AI_LOG(nationRecno, eventName, ...) \
	do { if( ai_log.is_enabled() ) ai_log.event(nationRecno, eventName, __VA_ARGS__); } while(0)

#endif
