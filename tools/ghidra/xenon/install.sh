#!/bin/sh
# builds and installs the "PowerPC:BE:64:Xenon-32addr" ghidra language: ghidra's own 64-bit big endian altivec
# language (the one XEXLoaderWV imports with) plus the xbox 360 vmx128 instructions from vmx128.sinc.
# run tools/ghidra.sh SetXenonLanguage.java with GHIDRA_WRITE=1 afterwards to move the project over.
set -e
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home}"
here="$(cd "$(dirname "$0")" && pwd)"
ghidra="$(brew --prefix ghidra)/libexec"
version="$(basename "$(ls -d "$HOME"/Library/ghidra/ghidra_*_PUBLIC | tail -1)")"
ext="$HOME/Library/ghidra/$version/Extensions/Xenon"
stock="$ghidra/Ghidra/Processors/PowerPC/data/languages"
lang="$ext/data/languages"

rm -rf "$ext"
mkdir -p "$lang"
cp "$stock"/*.sinc "$stock/ppc_64.pspec" "$stock/ppc_64_32.cspec" "$lang/"
cp "$here/vmx128.sinc" "$lang/"
# the embedded stvepx and stvepxl use the encodings of xenon's lvrxl and lvlxl
sed -i '' -e '/^:stvepx S,/,/^}/d' -e '/^:stvepxl S,/,/^}/d' "$lang/ppc_isa.sinc"
# newer opcode 4 instructions overlap the vmx128 encodings; keep only the original altivec set
python3 "$here/strip_isa.py" "$lang/altivec.sinc" "$lang/ppc_isa.sinc"
{ cat "$stock/ppc_64_isa_altivec_be.slaspec"; echo '@include "vmx128.sinc"'; } > "$lang/xenon.slaspec"

cat > "$lang/xenon.ldefs" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<language_definitions>
  <language processor="PowerPC"
            endian="big"
            size="32"
            variant="Xenon-32addr"
            version="1.0"
            slafile="xenon.sla"
            processorspec="ppc_64.pspec"
            id="PowerPC:BE:64:Xenon-32addr">
    <description>Xbox 360 Xenon: Power ISA big endian with Altivec, VMX128 and 32-bit addressing</description>
    <truncate_space space="ram" size="4"/>
    <compiler name="default" spec="ppc_64_32.cspec" id="default"/>
    <external_name tool="DWARF.register.mapping.file" name="ppc.dwarf"/>
  </language>
</language_definitions>
EOF

cat > "$lang/xenon.trans" <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<language_translation>
    <from_language version="1">PowerPC:BE:64:A2ALT-32addr</from_language>
    <to_language version="1">PowerPC:BE:64:Xenon-32addr</to_language>
    <map_compiler_spec from="default" to="default" />
</language_translation>
EOF

cat > "$ext/extension.properties" <<EOF
name=Xenon
description=Xbox 360 Xenon PowerPC language with VMX128
author=emergenceday
createdOn=$(date +%m/%d/%Y)
version=$(echo "$version" | sed -E 's/ghidra_([0-9.]+)_PUBLIC/\1/')
EOF
touch "$ext/Module.manifest"

"$ghidra/support/sleigh" "$lang/xenon.slaspec" "$lang/xenon.sla"
echo "installed $ext"
