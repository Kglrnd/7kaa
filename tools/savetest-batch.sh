#!/bin/bash
#
# Test saving and loading: every game A saves on a day (-savetest) and plays
# on, game B loads that saved game (-load) and plays to the same end. If
# saving and loading restore everything, the AI logs of A and B after the
# save day are identical; every difference shows data that got lost.
#
# Usage: tools/savetest-batch.sh [-n runs] [-y years] [-j jobs] [-s first-seed] [-o outdir] [-a] [-x "extra game options"]
#
#   -x   options for every game, e.g. -x "-cfg map_size=300"
#
#   -a   use the sanitizer build build-asan/src/7kaa (tools/sanitize-batch.sh -b
#        builds it), so memory errors while saving and loading are reported too
#
# The save day and the number of kingdoms (3 to 7) vary with the seed. Games
# run without display and sound.

set -u

runs=16
years=10
jobs=$(nproc)
seed=1
outdir=savetest-runs
asan=0

extra=""

while getopts "n:y:j:s:o:ax:h" opt; do
	case $opt in
		n) runs=$OPTARG ;;
		y) years=$OPTARG ;;
		j) jobs=$OPTARG ;;
		s) seed=$OPTARG ;;
		o) outdir=$OPTARG ;;
		x) extra=$OPTARG ;;
		a) asan=1 ;;
		*) sed -n '3,17p' "$0"; exit 1 ;;
	esac
done

top=$(cd "$(dirname "$0")/.." && pwd)
bin="$top/src/7kaa"
[ "$asan" = 1 ] && bin="$top/build-asan/src/7kaa"
[ -x "$bin" ] || { echo "Binary $bin not found, build it first." >&2; exit 1; }

mkdir -p "$outdir"
outdir=$(cd "$outdir" && pwd)
rm -rf "$outdir"/*

run_one() {
	local s=$1
	local maxday=$((years*365 - 30))
	local day=$(( 30 + (s*7919) % (maxday - 30) ))
	local ha="$outdir/home-$s-a" hb="$outdir/home-$s-b"
	mkdir -p "$ha" "$hb"
	local san="detect_leaks=0:halt_on_error=0:log_path=$outdir/report-$s"

	env -u DISPLAY -u WAYLAND_DISPLAY HOME="$ha" XDG_DATA_HOME="$ha" SKDATA="$top/data" \
		ASAN_OPTIONS="$san-a" UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=0:log_path=$outdir/report-$s-a" \
		timeout 3600 "$bin" -demo -noif -speed 99 -rnd $((s*7919)) -years "$years" -nations $((3 + s % 5)) $extra \
		-savetest "$day" -ailog "$outdir/game-$s-a.log" </dev/null >/dev/null 2>&1
	local rca=$?

	local save
	save=$(find "$ha" -name SAVETEST.SAV | head -1)
	if [ -z "$save" ]; then
		echo "$s day=$day NO_SAVE exit_a=$rca" >>"$outdir/results.txt"
		return
	fi

	env -u DISPLAY -u WAYLAND_DISPLAY HOME="$hb" XDG_DATA_HOME="$hb" SKDATA="$top/data" \
		ASAN_OPTIONS="$san-b" UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=0:log_path=$outdir/report-$s-b" \
		timeout 3600 "$bin" -load "$save" -noif -speed 99 -years "$years" \
		-ailog "$outdir/game-$s-b.log" </dev/null >/dev/null 2>&1
	local rcb=$?

	#--- compare everything after the save day ---#
	local saveDate
	saveDate=$(awk -F'\t' '$3=="SAVETEST" {print $1; exit}' "$outdir/game-$s-a.log")
	awk -F'\t' -v d="$saveDate" '$1 > d' "$outdir/game-$s-a.log" >"$outdir/after-$s-a.log"
	awk -F'\t' -v d="$saveDate" '$1 > d' "$outdir/game-$s-b.log" >"$outdir/after-$s-b.log"

	if cmp -s "$outdir/after-$s-a.log" "$outdir/after-$s-b.log"; then
		echo "$s day=$day saved=$saveDate IDENTICAL lines=$(wc -l <"$outdir/after-$s-a.log") exit=$rca/$rcb" >>"$outdir/results.txt"
	else
		local first
		first=$(diff "$outdir/after-$s-a.log" "$outdir/after-$s-b.log" | grep -m1 '^[<>]' | cut -c1-150)
		echo "$s day=$day saved=$saveDate DIFFERENT exit=$rca/$rcb first: $first" >>"$outdir/results.txt"
		mv "$save" "$outdir/save-$s.sav"		# keep the saved game to examine the difference
	fi
	rm -rf "$ha" "$hb"
}
export -f run_one
export outdir top bin years extra

echo "Running $runs save/load tests over $years years, $jobs in parallel -> $outdir"
seq "$seed" $((seed + runs - 1)) | xargs -P "$jobs" -I{} bash -c 'run_one {}'

echo
sort -n "$outdir/results.txt"
echo
echo "identical: $(grep -c IDENTICAL "$outdir/results.txt") of $runs"
if ls "$outdir"/report-* >/dev/null 2>&1; then
	echo
	echo "Sanitizer findings (count, first place):"
	cat "$outdir"/report-* | sed "s#$top/build-asan/##g" |
		awk '/^SUMMARY:|runtime error:/ { sub(/^SUMMARY: /, ""); n[$0]++ } END { for (k in n) printf "%6d  %s\n", n[k], k }' | sort -rn
fi
