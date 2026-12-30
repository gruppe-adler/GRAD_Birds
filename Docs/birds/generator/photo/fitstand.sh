#!/bin/bash
# fitstand.sh <bird> <Name>: skeleton + engine textures of a standing bird
cd "$GZ_BIRDS"; B="/c/Program Files/Blender Foundation/Blender 5.3/blender.exe"
"$B" -b --factory-startup --python-exit-code 1 -P raptor/stand_fit.py -- $1 2>&1 | grep "LODS\|joints\|Error\|line" ; raptor/venv/Scripts/python raptor/phototex.py $1 $2_Sit stand
