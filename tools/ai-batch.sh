#!/bin/bash
#
# Run many headless AI-only games and summarise the AI logs.
#
# Usage: tools/ai-batch.sh [-n runs] [-y years] [-k kingdoms] [-j jobs] [-s first-seed] [-o outdir]
#                         [-a "extra game options"] [-c CONFIG.DAT]
#
# Example: tools/ai-batch.sh -n 50 -a "-aggr 3 -cfg ai_human_bias=1"
#
# Every game is a "-demo" game (only AI kingdoms) without display or sound,
# running as fast as possible. One log per seed is written to <outdir>,
# then tools/ai-report.awk prints a summary over all of them.
# -c plays with the game settings of a CONFIG.DAT (land mass, terrain, ...).

set -u

runs=10
years=20
kingdoms=7
jobs=$(nproc)
seed=1
outdir=ai-runs
extra=""
config=""

while getopts "n:y:k:j:s:o:a:c:h" opt; do
	case $opt in
		n) runs=$OPTARG ;;
		y) years=$OPTARG ;;
		k) kingdoms=$OPTARG ;;
		j) jobs=$OPTARG ;;
		s) seed=$OPTARG ;;
		o) outdir=$OPTARG ;;
		a) extra=$OPTARG ;;
		c) config=$(realpath "$OPTARG") ;;
		*) sed -n '3,14p' "$0"; exit 1 ;;
	esac
done

top=$(cd "$(dirname "$0")/.." && pwd)
bin="$top/src/7kaa"
[ -x "$bin" ] || { echo "Binary $bin not found, build the game first." >&2; exit 1; }

mkdir -p "$outdir"
outdir=$(cd "$outdir" && pwd)
rm -f "$outdir"/seed-*.log "$outdir"/seed-*.err

echo "Running $runs games: $kingdoms kingdoms, $years years, $jobs in parallel, options '$extra' -> $outdir"
start=$(date +%s)

# Each game runs in its own home directory so config and save files of
# parallel games do not get in each other's way.
run_one() {
	local s=$1
	local home="$outdir/home-$s"
	mkdir -p "$home"
	if [ -n "$config" ]; then
		mkdir -p "$home/7kfans.com/7kaa"
		cp "$config" "$home/7kfans.com/7kaa/CONFIG.DAT"
	fi
	# No DISPLAY/WAYLAND_DISPLAY: a test game can never open a window or dialog.
	env -u DISPLAY -u WAYLAND_DISPLAY \
		HOME="$home" XDG_DATA_HOME="$home" XDG_CONFIG_HOME="$home" SKDATA="$top/data" \
		timeout 1800 "$bin" -demo -noif -speed 99 -rnd "$s" -years "$years" \
		-nations "$kingdoms" -ailog "$outdir/seed-$s.log" $extra \
		</dev/null >"$outdir/seed-$s.err" 2>&1
	local rc=$?
	rm -rf "$home"
	[ $rc -eq 0 ] || echo "seed $s: exit code $rc (see seed-$s.err)" >&2
	[ -s "$outdir/seed-$s.err" ] || rm -f "$outdir/seed-$s.err"
}
export -f run_one
export outdir top bin years kingdoms extra config

seq "$seed" $((seed + runs - 1)) | xargs -P "$jobs" -I{} bash -c 'run_one {}'

echo "Done in $(( $(date +%s) - start ))s"
echo
awk -f "$top/tools/ai-report.awk" "$outdir"/seed-*.log
