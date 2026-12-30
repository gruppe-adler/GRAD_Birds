#!/bin/bash
# stand1.sh <bird>: mesh, unroll, textures, pictures
cd "$GZ_BIRDS"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"; V=raptor/venv/Scripts/python
$V raptor/stand.py $1 geo && "$B" -b --factory-startup --python-exit-code 1 -P raptor/stand_uv.py -- $1 2>&1 | grep "^UV\|Error\|line" && $V raptor/stand.py $1 tex && "$B" -b --factory-startup --python-exit-code 1 -P raptor/stand_pv.py -- $1 2>&1 | grep "Error\|line"; python tools/pvsheet.py $1
