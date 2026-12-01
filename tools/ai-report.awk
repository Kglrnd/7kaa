#!/usr/bin/awk -f
#
# Summarise AI logs written with "7kaa -ailog <file>".
#
# Usage: awk -f tools/ai-report.awk ai-runs/seed-*.log

BEGIN { FS = "\t" }

# Turn "a=1 b=x" into the array kv.
function parse(s,    n, i, parts, p) {
	delete kv
	n = split(s, parts, " ")
	for( i = 1; i <= n; i++ ) {
		p = index(parts[i], "=")
		if( p ) kv[substr(parts[i], 1, p-1)] = substr(parts[i], p+1)
	}
}

FNR == 1 { games++; delete atk_n; n_atk_open = 0 }

function day_of(d) { return (substr(d,1,4)-1000)*365 + (substr(d,6,2)-1)*30 + substr(d,9,2) }

{
	ev = $3
	parse($4)
	events[ev]++
}

ev == "RELATION" {
	rel[kv["from"] "->" kv["to"]]++
	if( kv["to"] == "hostile" ) wars++
	if( kv["from"] == "hostile" ) peaces++
	if( kv["to"] == "alliance" ) alliances++
	if( (kv["from"] == "alliance" || kv["from"] == "friendly") && kv["to"] != "alliance" ) broken++
}

ev == "TALK"  { talk[kv["type"]]++ }
ev == "REPLY" { reply[kv["type"]]++; if( kv["answer"] == "accept" ) accept[kv["type"]]++ }

ev == "ATTACK" {
	attacks++
	if( kv["defense"] == 1 ) defenses++
	if( kv["target"] == "N0" ) attacks_independent++
	if( kv["target_force"] > 0 ) { ratio_sum += kv["force"] / kv["target_force"]; ratio_n++ }
}

ev == "PLAN_ATTACK" { plans++; if( kv["target_human"] == 1 ) plans_human++ }
ev == "CAPTURE"     { captures++; if( kv["started"] == 1 ) captures_started++ }
ev == "SURRENDER"   { surrenders++; arch_defeated[arch[FILENAME, $2]]++ }
ev == "DEFEATED"    { defeats++; arch_defeated[arch[FILENAME, $2]]++ }
ev == "UNITE_AGAINST" { unites++ }

ev == "NATION" {
	nations_total++
	arch[FILENAME, $2] = kv["archetype"]
	if( kv["ai"] == 1 ) arch_count[kv["archetype"]]++
}

ev == "PRICES" {
	y = substr($1,1,4)+0
	for( k in kv ) if( k !~ /ratio/ ) {
		pr_sum[y, k] += kv[k]; pr_n[y, k]++
		if( kv[k]+0 <= 30 ) pr_low[k]++
		if( kv[k]+0 >= 250 ) pr_high[k]++
		pr_all[k]++
	}
	if( y > pr_last ) pr_last = y
	if( !pr_first || y < pr_first ) pr_first = y
}

ev == "STATS" && kv["losses"] != "" {
	war_kills[FILENAME, $2] = kv["kills"]; war_losses[FILENAME, $2] = kv["losses"]
	war_retreats += kv["retreats"]
}

ev == "ATTACK" && kv["defense"] == 0 && kv["target"] != "N0" {
	off_attacks++
	n_atk_open++; atk_nat[n_atk_open] = $2; atk_tgt[n_atk_open] = kv["target"]; atk_day[n_atk_open] = day_of($1); atk_done[n_atk_open] = 0
	if( kv["dist"] != "" ) {
		d = kv["dist"] + 0
		b = d < 50 ? 1 : d < 100 ? 2 : d < 150 ? 3 : 4
		atk_bucket[n_atk_open] = b; dist_n[b]++; dist_sum += kv["dist"]; dist_cnt++
	}
}

ev == "TOWN_CHANGE" && kv["from"] != "N0" && kv["rebel"] == 0 {
	towns_conquered++
	t = day_of($1)
	for( i = 1; i <= n_atk_open; i++ )
		if( !atk_done[i] && atk_nat[i] == $2 && atk_tgt[i] == kv["from"] && t >= atk_day[i] && t - atk_day[i] <= 120 ) { atk_done[i] = 1; atk_success++; dist_ok[atk_bucket[i]]++ }
}

ev == "STATS" && kv["sales"] != "" {
	y = substr($1,1,4)+0
	st_sales[y] += kv["sales"]; st_exports[y] += kv["exports"]; st_cash[y] += kv["cash"]; st_n[y]++
}

ev == "GOAL"     { goal_started[kv["archetype"] " " kv["goal"]]++; goal_total[kv["goal"]]++ }
ev == "GOAL_END" { goal_result[kv["goal"] " " kv["result"]]++ }

ev == "FINAL" {
	a = arch[FILENAME, $2]
	final_sum[a] += kv["rank_overall"]; final_n[a]++
	if( kv["rank_overall"] > best_rank[FILENAME] ) { best_rank[FILENAME] = kv["rank_overall"]; best_arch[FILENAME] = a }
}

ev == "TREATY"         { treaty[kv["type"] " " kv["years"] "y"]++; treaties++ }
ev == "TREATY_EXPIRED" { expired++ }
ev == "PACT"           { pacts++ }
ev == "PACT_END"       { pact_ends++ }
ev == "BREACH"         { breach[kv["type"]]++; breaches++ }
ev == "ASSASSINATION"  { assassinations++; if( kv["killed"] == 1 ) assassinations_killed++; compensation += kv["compensation"] }
ev == "WORLD" { y = substr($1,1,4)+0; w_plants[y] += kv["plants"]; w_block[y] += kv["blocking"]; w_near[y] += kv["near_building"]; w_n[y]++; if( y > w_last ) w_last = y; if( !w_first || y < w_first ) w_first = y }
ev == "DEMOLISH"       { demolish[kv["firm"] " " kv["reason"]]++; demolished++ }

ev == "GAME_END" {
	survivors_sum += kv["survivors"]
	end_reason[kv["reason"]]++
	last_year = substr($1, 1, 4)
}

function pct(a, b) { return b ? sprintf("%5.1f%%", 100 * a / b) : "   - " }
function per(a)    { return games ? sprintf("%7.1f", a / games) : "-" }

END {
	if( !games ) { print "No logs."; exit 1 }

	printf "Games: %d   kingdoms per game: %.1f   survivors at end: %.1f\n", games, nations_total / games, survivors_sum / games
	printf "Game end:"
	for( r in end_reason ) printf "  %s=%d", r, end_reason[r]
	print "\n"

	print "Per game (average)"
	printf "  wars declared         %s\n", per(wars)
	printf "  cease-fires           %s\n", per(peaces)
	printf "  alliances formed      %s\n", per(alliances)
	printf "  treaties broken       %s\n", per(broken)
	printf "  attack plans          %s   (against humans %s)\n", per(plans), pct(plans_human, plans)
	printf "  attacks launched      %s   (defensive %s, on independents %s)\n", per(attacks), pct(defenses, attacks), pct(attacks_independent, attacks)
	printf "  avg force ratio       %7.2f   (attacker / target)\n", ratio_n ? ratio_sum / ratio_n : 0
	printf "  capture attempts      %s   (started %s)\n", per(captures), pct(captures_started, captures)
	printf "  surrenders            %s\n", per(surrenders)
	printf "  kingdoms defeated     %s\n", per(defeats)
	printf "  unite against leader  %s\n", per(unites)
	print ""

	print "Timed treaties (per game)"
	printf "  treaties formed       %s\n", per(treaties)
	for( t in treaty ) printf "    %-28s %s\n", t, per(treaty[t])
	printf "  treaties expired      %s\n", per(expired)
	printf "  offensive pacts       %s   (ended %s)\n", per(pacts), per(pact_ends)
	printf "  breaches              %s   (1 end early, 2 attack, 3 refuse call, 4 separate peace, 5 assassination:", per(breaches)
	for( b in breach ) printf " %s=%s", b, per(breach[b])
	print ")"
	print ""

	printf "Assassinations of treaty partners: %s   (killed %s, compensation paid %s)\n\n", per(assassinations), per(assassinations_killed), per(compensation)

	printf "Buildings demolished by the AI (per game) %s\n", per(demolished)
	for( d in demolish ) printf "  %-28s %s\n", d, per(demolish[d])
	print ""

	print "Plants (average over games): year, plants, blocking a passage, next to buildings"
	for( y = w_first ; y <= w_last ; y += 5 )
		if( w_n[y] ) printf "  %d  %7.0f  %6.0f  %6.0f\n", y, w_plants[y]/w_n[y], w_block[y]/w_n[y], w_near[y]/w_n[y]
	print ""

	print "Archetypes: kingdoms, defeated or surrendered, survived to the end, avg final overall rank, leading at the end"
	for( f in best_arch ) arch_won[best_arch[f]]++
	for( a in arch_count )
		printf "  %-10s %5d  %5d  %5d   %5.1f   %4d\n", a, arch_count[a], arch_defeated[a], final_n[a], final_n[a] ? final_sum[a] / final_n[a] : 0, arch_won[a]
	print ""

	print "Long-term goals: started per game, results (success/timeout/fail/target_gone)"
	for( g in goal_total )
		printf "  %-8s %s   %4d / %4d / %4d / %4d\n", g, per(goal_total[g]), goal_result[g " success"], goal_result[g " timeout"], goal_result[g " fail"], goal_result[g " target_gone"]
	print "  by archetype:"
	for( k in goal_started ) printf "    %-20s %s\n", k, per(goal_started[k])
	print ""

	if( pr_last ) {
		print "World prices in % of the classic price (average; months at <=30% / >=250%)"
		printf "  year  "
		split("raw1 raw2 raw3 prod1 prod2 prod3", pk, " ")
		for( i = 1; i <= 6; i++ ) printf " %6s", pk[i]
		print ""
		for( y = pr_first ; y <= pr_last ; y += 4 ) {
			printf "  %d  ", y
			for( i = 1; i <= 6; i++ ) printf " %6.0f", pr_n[y, pk[i]] ? pr_sum[y, pk[i]] / pr_n[y, pk[i]] : 0
			print ""
		}
		printf "  low/high"
		for( i = 1; i <= 6; i++ ) printf " %s/%s", pct(pr_low[pk[i]], pr_all[pk[i]]), pct(pr_high[pk[i]], pr_all[pk[i]])
		print "\n"
	}

	print "Per kingdom and year: sales to towns, exports, cash"
	for( y = pr_first ; y <= pr_last ; y += 4 )
		if( st_n[y] ) printf "  %d  %8.0f %8.0f %8.0f\n", y, st_sales[y]/st_n[y], st_exports[y]/st_n[y], st_cash[y]/st_n[y]
	print ""

	if( off_attacks ) {
		for( k in war_kills ) { sum_kills += war_kills[k]; sum_losses += war_losses[k] }
		print "War (per game)"
		printf "  soldiers killed/lost   %s / %s\n", per(sum_kills), per(sum_losses)
		printf "  soldiers retreating    %s\n", per(war_retreats)
		printf "  attacks on kingdoms    %s   (a town of the target taken within 120 days: %s)\n", per(off_attacks), pct(atk_success, off_attacks)
		printf "  towns taken between kingdoms (not from rebels or independents) %s\n", per(towns_conquered)
		if( dist_cnt ) {
			printf "  march distance (farthest camp)  avg %.0f; attacks / town taken within 120 days:\n", dist_sum / dist_cnt
			split("<50 50-99 100-149 150+", dname, " ")
			for( b = 1; b <= 4; b++ )
				printf "    %-8s %6s  %s\n", dname[b], per(dist_n[b]), pct(dist_ok[b], dist_n[b])
		}
		print ""
	}

	print "Diplomacy: sent / answered / accepted"
	for( t in talk )
		printf "  %-26s %6d %6d  %s\n", t, talk[t], reply[t], pct(accept[t], reply[t])
	print ""

	print "Relation changes"
	for( r in rel )
		printf "  %-22s %6d\n", r, rel[r]
}
