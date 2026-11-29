#!/bin/bash
#
# Measure the fighting strength of the races: every pair of races fights
# duels of equal armies of soldiers (both sides of the map, several
# combat levels, several maps) and the win rates are printed.
#
# Usage: tools/duel-matrix.sh [-n seeds] [-c count] [-l "20 50 80 100"] [-j jobs] [-o outdir] [-a "extra options"]

set -u

seeds=10
count=20
levels="20 50 80 100"
jobs=$(nproc)
outdir=duel-runs
extra=""

while getopts "n:c:l:j:o:a:h" opt; do
	case $opt in
		n) seeds=$OPTARG ;;
		c) count=$OPTARG ;;
		l) levels=$OPTARG ;;
		j) jobs=$OPTARG ;;
		o) outdir=$OPTARG ;;
		a) extra=$OPTARG ;;
		*) sed -n '3,8p' "$0"; exit 1 ;;
	esac
done

top=$(cd "$(dirname "$0")/.." && pwd)
bin="$top/src/7kaa"
[ -x "$bin" ] || { echo "Binary $bin not found, build the game first." >&2; exit 1; }

mkdir -p "$outdir"
outdir=$(cd "$outdir" && pwd)
rm -f "$outdir"/duel-*.log

duel_one() {
	local a=$1 b=$2 lvl=$3 s=$4
	local home="$outdir/home-$a-$b-$lvl-$s"
	mkdir -p "$home"
	env -u DISPLAY -u WAYLAND_DISPLAY \
		HOME="$home" XDG_DATA_HOME="$home" XDG_CONFIG_HOME="$home" SKDATA="$top/data" \
		timeout 300 "$bin" -duel "$a,$b,$count,$lvl" -noif -speed 99 -rnd "$s" \
		-ailog "$outdir/duel-$a-$b-$lvl-$s.log" $extra </dev/null >/dev/null 2>&1
	rm -rf "$home"
}
export -f duel_one
export outdir top bin count extra

for lvl in $levels; do
	for a in $(seq 1 10); do
		for b in $(seq 1 10); do
			[ "$a" = "$b" ] && continue
			for s in $(seq 1 "$seeds"); do
				echo "$a $b $lvl $s"
			done
		done
	done
done | xargs -P "$jobs" -L 1 bash -c 'duel_one "$@"' _

cat "$outdir"/duel-*.log | awk -F'\t' '
$3 == "DUEL" {
	n = split($4, p, " ")
	for( i = 1; i <= n; i++ ) { split(p[i], kv, "="); v[kv[1]] = kv[2] }
	a = v["race_a"]; b = v["race_b"]; l = v["combat"]; w = v["winner"]
	sa = (w == 1) ? 1 : (w == 0 ? 0.5 : 0)
	score[a, l] += sa;     games[a, l]++
	score[b, l] += 1 - sa; games[b, l]++
	pair[a, b] += sa;      pairn[a, b]++
	pair[b, a] += 1 - sa;  pairn[b, a]++
	races[a] = 1; races[b] = 1; lvls[l] = 1
}
END {
	nl = 0; for( l in lvls ) lv[++nl] = l + 0
	asort(lv)

	#--- races sorted by total win rate ---#
	nr = 0
	for( r in races ) {
		tot = 0; totn = 0
		for( l in lvls ) { tot += score[r, l]; totn += games[r, l] }
		rate[r] = tot / totn; order[++nr] = r
	}
	for( i = 1; i <= nr; i++ ) for( j = i+1; j <= nr; j++ ) if( rate[order[j]] > rate[order[i]] ) { t = order[i]; order[i] = order[j]; order[j] = t }

	printf "Win rate of each race against all others, by combat level\n%-10s", "Race"
	for( i = 1; i <= nl; i++ ) printf " %6d", lv[i]
	printf "   total\n"
	for( k = 1; k <= nr; k++ ) {
		r = order[k]; printf "%-10s", r
		for( i = 1; i <= nl; i++ ) { l = lv[i]; printf " %5.0f%%", 100 * score[r, l] / games[r, l] }
		printf "  %5.0f%%\n", 100 * rate[r]
	}
	printf "\nWin rate of the row race against the column race (all levels)\n%-10s", ""
	for( k = 1; k <= nr; k++ ) printf " %5.5s", order[k]
	print ""
	for( k = 1; k <= nr; k++ ) {
		r = order[k]; printf "%-10s", r
		for( m = 1; m <= nr; m++ ) { c = order[m]; if( r == c ) printf "     -"; else printf " %4.0f%%", 100 * pair[r, c] / pairn[r, c] }
		print ""
	}
}'
