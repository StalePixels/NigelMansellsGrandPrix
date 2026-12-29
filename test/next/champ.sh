#!/bin/sh
# champ.sh: a championship by script: a name, the circuit's page, qualifying, the grid, the start, the results, the table, the next
# circuit, save. The laps are not driven: their results are written into the state. It prints the folder of the run.
here=$(cd "$(dirname "$0")" && pwd)
o() { python3 -B "$here/offsets.py" race_t "$1"; }
MANSELL_KEYS="260,2,6;300,D,6;330,ENTER,6;390,2,6;1300,SPACE,6;1390,3,6;1440,1,6;1500,CAPS,40;1500,SPACE,40;1560,M,6;1620,6,6;1660,1,6" \
MANSELL_POKES="470,race,$(o laps),3;470,race,$(o best),82;470,race,$(o dead),255;940,race,$(o seconds2),24;1010,race,$(o over),1" \
MANSELL_SHOTS="315 375 440 560 860 930 990 1040 1250 1350 1420 1480 1590 1640 1700" \
MANSELL_SHOW="race,$(o mode) race,$(o laps) race,$(o dead) race,$(o over) race,$(o lights) race,$(o grid)" \
    "$here/look.sh" champ ${1:-55} "$here/flow.lua"
