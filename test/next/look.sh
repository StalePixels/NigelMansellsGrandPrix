#!/bin/sh
# look.sh NAME SECONDS PROBE: one run in the pinesy harness, with a Lua probe and without sound. Prints the folder of the run.
# MANSELL_HARNESS is the folder of pinesy-harness. MANSELL_BUILD is debug or release. MANSELL_HZ=60: 60 pictures a second.
# PINESY_HARNESS_IMAGES is where the harness makes its SD card images.
# MANSELL_DISK=no: the original is not on the card. MANSELL_NET=yes: with the network, at real speed.
: "${MANSELL_HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd); build=${MANSELL_BUILD:-release}
name=$1; seconds=$2; probe=$3
out=$root/build/test/next; mkdir -p "$out"; scn="$out/$name.scn"
[ -f "$out/disk.dsk" ] || cp "$root/original/Nigel Mansell's Grand Prix.dsk" "$out/disk.dsk"
cat > "$scn" <<END
put $root/build/$build/NigelMansellsGrandPrix.nex /nm/nm.nex
$([ "$MANSELL_DISK" = no ] || echo put $out/disk.dsk /nm/disk.dsk)
autostart $([ "$MANSELL_HZ" = 60 ] && echo 'OUT 9275,5: OUT 9531,5' || echo 'PRINT "50"')
autostart .cd "/nm"
$([ "$MANSELL_DISK" = no ] || echo "autostart MOVE \"disk.dsk\" TO \"Nigel Mansell's Grand Prix.dsk\"")
autostart .nexload nm.nex
$([ "$MANSELL_NET" = yes ] || printf 'no-network\nmame -nothrottle')
seconds $seconds
timeout 100
END
MANSELL_MAP="$root/build/$build/tmp/NigelMansellsGrandPrix.map" MANSELL_TESTS=$here PINESY_HARNESS_PROBE=$probe \
    PINESY_HARNESS_RUNS=$out \
    python3 "$MANSELL_HARNESS/run.py" "$scn" > "$out/$name.out" 2>&1
image=$(readlink "$out/$name/latest/sd.img") && [ -f "$image" ] && rm "$image"
echo "$out/$name/latest"
