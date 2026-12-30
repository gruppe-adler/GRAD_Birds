#!/bin/bash
# fly_all.sh: all flying models again (skeleton, eyes, legs), four at a time
cd "$GZ_BIRDS"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"; i=0
for p in ${*:-griffon:Vulture eagle:Eagle bearded:BeardedVulture chukar:Chukar dove:Dove sparrow:Sparrow roller:Roller swallow:Swallow kestrelmale:KestrelMale kestrel:Kestrel crow:Crow chough:Chough magpie:Magpie}; do
( "$B" -b --factory-startup --python-exit-code 1 -P raptor/plan_fit.py -- ${p%:*} ${p#*:} > work/fl_${p#*:}.log 2>&1 || echo "FAILED $p"; grep "^LODS\|^EYES\|^LEGS\|^THIGH\|Error" work/fl_${p#*:}.log | sed "s/^/${p#*:} /" ) & i=$((i+1)); [ $((i%4)) = 0 ] && wait; done; wait
