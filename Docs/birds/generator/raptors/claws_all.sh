#!/bin/bash
# claws_all.sh <bird...>: standing models with toe joints -> raptor/out/*.fbx, three at a time
cd "$GZ_BIRDS"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
one(){ case $1 in crow|chough|magpie) S="raptor/sitbird.py -- $1";; *) S="raptor/stand_fit.py -- $1";; esac; "$B" -b --factory-startup --python-exit-code 1 -P $S > work/cl_$1.log 2>&1 || echo "FAILED $1"; echo "== $1 $(grep -c '^toe [LR]' work/cl_$1.log) toes $(grep 'LODS\|EXPORT' work/cl_$1.log)"; grep "Error\|assert" work/cl_$1.log; }
i=0; for b in $*; do one $b & i=$((i+1)); [ $((i%4)) = 0 ] && wait; done; wait
