#!/bin/sh
# starts the ghidra server (tools/server/ghidra_server.py) on the project and keeps it in the foreground. queries then
# go through tools/gs.sh, which answers in well under a second instead of the seconds a tools/ghidra.sh run takes.
# extra arguments are passed on: --write lets scripts change and save the project. while the server runs it holds
# the project, so tools/ghidra.sh cannot open it. first run tools/server/setup.sh once to make the venv.
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/emergenceday-ghidra}"
tools="$(cd "$(dirname "$0")" && pwd)"
# the default 2G heap runs out on big xex files
exec "$tools/.venv/bin/python" "$tools/server/ghidra_server.py" "$GHIDRA_PROJECT" emergenceday default.xex \
    --scripts "$tools/ghidra" --heap "${GHIDRA_HEADLESS_MAXMEM:-5G}" "$@"
