#!/bin/bash
#
# Find map ids where the player starts alone on an island, for example to
# test gods or strategies undisturbed. The maps are created with the
# saved game settings (CONFIG.DAT), so the ids only fit these settings.
#
# Usage: tools/map-scan.sh [-f first-id] [-n count] [-m min-island-size]
#                          [-v min-villages] [-l min-monster-lairs] [-j jobs] [-c CONFIG.DAT]
#
# Prints the matching ids, best (largest island) first.

set -u

first=1
count=2000
minsize=2000
minvillages=3
minlairs=1
jobs=$(nproc)
config="$HOME/.local/share/7kfans.com/7kaa/CONFIG.DAT"

while getopts "f:n:m:v:l:j:c:h" opt; do
	case $opt in
		f) first=$OPTARG ;;
		n) count=$OPTARG ;;
		m) minsize=$OPTARG ;;
		v) minvillages=$OPTARG ;;
		l) minlairs=$OPTARG ;;
		j) jobs=$OPTARG ;;
		c) config=$OPTARG ;;
		*) sed -n '3,11p' "$0"; exit 1 ;;
	esac
done

top=$(cd "$(dirname "$0")/.." && pwd)
bin="$top/src/7kaa"
[ -x "$bin" ] || { echo "Binary $bin not found, build the game first." >&2; exit 1; }
[ -f "$config" ] || { echo "No saved game settings $config, start a single player game once first." >&2; exit 1; }

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# Every map is created in its own home with a copy of the settings, so the
# real settings are never touched.
scan_one() {
	local id=$1
	local home="$work/home-$id"
	mkdir -p "$home/7kfans.com/7kaa"
	cp "$config" "$home/7kfans.com/7kaa/CONFIG.DAT"
	env -u DISPLAY -u WAYLAND_DISPLAY HOME="$home" XDG_DATA_HOME="$home" SKDATA="$top/data" \
		timeout 120 "$bin" -mapscan "$id" -noif -ailog "$work/scan-$id.log" </dev/null >/dev/null 2>&1
	grep -h MAPSCAN "$work/scan-$id.log" 2>/dev/null | cut -f4
	rm -rf "$home" "$work/scan-$id.log"
}
export -f scan_one
export work top bin config

seq "$first" $((first + count - 1)) | xargs -P "$jobs" -I{} bash -c 'scan_one {}' > "$work/all.txt"

echo "Scanned $(wc -l < "$work/all.txt") maps with the settings in $config"
head -1 "$work/all.txt" | grep -o "ai_count=.*" |
	awk '{ split("Normans Maya Greeks Vikings Persians Chinese Japanese Egyptians Mughuls Zulus", r, " ");
	       match($0, /race=[0-9]+/); id = substr($0, RSTART+5, RLENGTH-5) + 0;
	       print $0 "  (" (id ? r[id] : "random") ")" }'
echo

awk -v minsize="$minsize" -v minvillages="$minvillages" -v minlairs="$minlairs" '
{
	delete v
	for( i = 1; i <= NF; i++ ) { split($i, kv, "="); v[kv[1]] = kv[2] }
	if( v["other_kingdoms"] == 0 && v["island_size"] >= minsize &&
		 v["villages"] >= minvillages && v["monster_lairs"] >= minlairs )
		printf "%8d  %6d  %5d  %4d  %5d  %4d\n", v["map_id"], v["island_size"], v["largest_land"], v["villages"], v["village_pop"], v["monster_lairs"]
}' "$work/all.txt" | sort -k2 -nr | { echo "  Map-ID  Insel  größte  Dörfer  Einw.  Höhlen"; cat; }
