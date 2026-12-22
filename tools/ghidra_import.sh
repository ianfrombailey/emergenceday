#!/bin/sh
# creates the ghidra project from game/default.xex. when update/default.xexp exists, tools/xex_patch.py first applies
# that title update and writes an unencrypted, uncompressed xex next to the project, and that file is imported.
# needs the XEXLoaderWV extension installed in ghidra. replaces any existing default.xex in the project, so back the
# project up first if it holds manual work. XEXLoaderWV imports with the stock altivec language, so the project is
# moved to the xenon language (vmx128) afterwards; tools/ghidra/xenon/install.sh builds that language when it is
# missing or older than its sources.
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
# the default 2G heap runs out on big xex files
export GHIDRA_HEADLESS_MAXMEM="${GHIDRA_HEADLESS_MAXMEM:-5G}"
root="$(cd "$(dirname "$0")/.." && pwd)"
GHIDRA_PROJECT="${GHIDRA_PROJECT:-/Users/ian/Documents/Code/emergenceday-ghidra}"
headless="$(brew --prefix ghidra)/libexec/support/analyzeHeadless"
sla="$(ls -d "$HOME"/Library/ghidra/ghidra_*_PUBLIC | tail -1)/Extensions/Xenon/data/languages/xenon.sla"
if [ ! -f "$sla" ] || [ -n "$(find "$root/tools/ghidra/xenon" -newer "$sla" -type f)" ]; then
    sh "$root/tools/ghidra/xenon/install.sh" | tail -1
fi
mkdir -p "$GHIDRA_PROJECT"
input="$root/game/default.xex"
if [ -f "$root/update/default.xexp" ]; then
    mkdir -p "$GHIDRA_PROJECT/patched"
    input="$GHIDRA_PROJECT/patched/default.xex"
    python3 -I "$root/tools/xex_patch.py" "$root/game/default.xex" "$root/update/default.xexp" "$input" || exit 1
fi
"$headless" "$GHIDRA_PROJECT" emergenceday -import "$input" -overwrite \
    -analysisTimeoutPerFile 14400 -scriptPath "$root/tools/ghidra" -preScript ImportOptions.java \
    -postScript PdataFunctions.java -postScript AddLisRefs.java -postScript SetXenonLanguage.java \
    -postScript Redisassemble.java 2>&1 | grep --line-buffered -E 'REPORT|ERROR|XEX Loader|^INFO  [A-Za-z]+\.java> '
