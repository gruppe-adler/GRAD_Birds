#!/bin/bash
# full.sh <bird> <Name>: photos -> mesh, LODs, skeleton, engine textures, check of the wing surfaces
cd "$GZ_BIRDS"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
raptor/venv/Scripts/python -W ignore raptor/plan.py $1 2>&1 | grep -E "rror|line [0-9]" | sed "s/^/$2 /"
"$B" -b --factory-startup --python-exit-code 1 -P raptor/plan_fit.py -- $1 $2 2>&1 | grep -E "LODS|rror|line" | sed "s/^/$2 /"
raptor/venv/Scripts/python raptor/phototex.py $1 $2 | cut -c1-40 &
"$B" -b --factory-startup --python-exit-code 1 -P raptor/through.py -- $2 2>&1 | grep -E "THROUGH|rror"; wait
