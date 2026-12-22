#!/bin/sh
# matches every function against a bsim database of earlier decomps (tools/ghidra/BSimMatches.java) and writes a
# report of what each match is in the decomp it came from (tools/bsim/report.py): tools/bsim_matches.sh <out dir>
# [report options...]. BSIM_DB is the database and BSIM_SEEDS the "<ghidra project dir> <repo dir>" list of the
# programs in it. goes through the ghidra server when one is running, else through tools/ghidra.sh.
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/emergenceday-ghidra}"
export GHIDRA_SOCKET="${GHIDRA_SOCKET:-$GHIDRA_PROJECT/emergenceday.sock}"
BSIM_DB="${BSIM_DB:-/Users/ian/Documents/Code/tools/decomp tools/bsim/db/xbox360}"
BSIM_SEEDS="${BSIM_SEEDS:-/Users/ian/Documents/Code/tools/decomp tools/bsim/seeds-xbox360.txt}"
tools="$(cd "$(dirname "$0")" && pwd)"
[ -n "$1" ] || { echo "usage: tools/bsim_matches.sh <out dir> [report options...]"; exit 2; }
mkdir -p "$1"; out="$(cd "$1" && pwd)"; shift
run="$tools/ghidra.sh"
[ -S "$GHIDRA_SOCKET" ] && run="$tools/gs.sh"
"$run" BSimMatches.java "file:$BSIM_DB" "$out/matches.tsv" || exit 1
python3 "$tools/bsim/report.py" "$out/matches.tsv" "$BSIM_SEEDS" -o "$out/report.csv" "$@"
