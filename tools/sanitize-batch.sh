#!/bin/bash
#
# Find memory errors and undefined behaviour: build the game with
# AddressSanitizer and UndefinedBehaviorSanitizer in build-asan/ (a copy of
# the source tree, the normal build stays untouched), run many headless AI
# games with it and list every distinct finding with its call stack.
#
# Usage: tools/sanitize-batch.sh [-n runs] [-y years] [-j jobs] [-s first-seed] [-o outdir] [-b] [-x "extra game options"]
#
#   -x   options for every game, e.g. -x "-cfg map_size=300"
#
#   -b   only build, don't run games
#
# The number of kingdoms varies from 3 to 7 with the seed. Games run without
# display and sound. Run it in the build environment (distrobox 7kaa-dev)
# after ./configure has been run in the source tree.

set -u

runs=16
years=25
jobs=$(nproc)
seed=1
outdir=sanitize-runs
buildonly=0

extra=""

while getopts "n:y:j:s:o:bx:h" opt; do
	case $opt in
		n) runs=$OPTARG ;;
		y) years=$OPTARG ;;
		j) jobs=$OPTARG ;;
		s) seed=$OPTARG ;;
		o) outdir=$OPTARG ;;
		x) extra=$OPTARG ;;
		b) buildonly=1 ;;
		*) sed -n '3,16p' "$0"; exit 1 ;;
	esac
done

top=$(cd "$(dirname "$0")/.." && pwd)
build="$top/build-asan"
[ -f "$top/src/Makefile" ] || { echo "Run ./configure in $top first." >&2; exit 1; }

#------- copy the configured source tree and build it with the sanitizers -------#

mkdir -p "$build"
(cd "$top" && tar --exclude=./.git --exclude=./data --exclude=./build-asan --exclude="./$outdir" \
	--exclude=./ai-runs --exclude='*.o' --exclude='*.a' --exclude=./src/7kaa -cf - .) | tar -xf - -C "$build" --keep-newer-files 2>/dev/null

flags='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize=vptr -fsanitize-recover=address'
echo "Building $build/src/7kaa with sanitizers ..."
make -s -j"$jobs" -C "$build/src" CXXFLAGS="$flags" LDFLAGS='-fsanitize=address,undefined' >"$build/build.log" 2>&1 ||
	{ echo "Build failed, see $build/build.log" >&2; exit 1; }
[ "$buildonly" = 1 ] && exit 0

#------- run the games -------#

mkdir -p "$outdir"
outdir=$(cd "$outdir" && pwd)
rm -rf "$outdir"/*

run_one() {
	local s=$1
	local home="$outdir/home-$s"
	mkdir -p "$home"
	env -u DISPLAY -u WAYLAND_DISPLAY HOME="$home" XDG_DATA_HOME="$home" SKDATA="$top/data" \
		ASAN_OPTIONS="detect_leaks=0:halt_on_error=0:log_path=$outdir/report-$s" \
		UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=0:log_path=$outdir/report-$s" \
		timeout 3600 "$build/src/7kaa" -demo -noif -speed 99 -rnd $((s*7919)) -years "$years" \
		-nations $((3 + s % 5)) $extra -ailog "$outdir/game-$s.log" </dev/null >"$outdir/out-$s.txt" 2>&1
	echo "$s $?" >>"$outdir/exits.txt"
	rm -rf "$home"
}
export -f run_one
export outdir top build years extra

echo "Running $runs games over $years years, $jobs in parallel -> $outdir"
seq "$seed" $((seed + runs - 1)) | xargs -P "$jobs" -I{} bash -c 'run_one {}'

#------- summary: every distinct finding once, with the first stack frames -------#

echo
echo "Games not ending normally (seed exit-code):"
awk '$2 != 0' "$outdir/exits.txt" | sort -n | sed 's/^/  /'
echo
echo "Findings (count, first place):"
cat "$outdir"/report-* 2>/dev/null | sed "s#$build/##g" |
	awk '/^SUMMARY:|runtime error:/ { sub(/^SUMMARY: /, ""); n[$0]++ } END { for (k in n) printf "%6d  %s\n", n[k], k }' |
	sort -rn
echo
echo "Full reports with call stacks: $outdir/report-*"
