# all.sh: solves both wings of all kinds, eight at a time, writes the picture work/bk/fold_all.jpg
cd "$GZ_BIRDS"; export OMP_NUM_THREADS=1 OPENBLAS_NUM_THREADS=1; PY=raptor/venv/Scripts/python
for k in ${@:-Sparrow Swallow Dove Roller Kestrel KestrelMale Magpie Chough Crow Chukar Eagle Vulture BeardedVulture}; do echo $k:L; echo $k:R; done | xargs -P 9 -n 1 $PY fold/solve.py
$PY -c "
import sys,json; sys.path.insert(0,'fold'); from solve import show
from lib import KINDS
for k in KINDS: t=json.load(open(f'fold/{k}_L.json')); t.update(json.load(open(f'fold/{k}_R.json'))); show(k,t)"; python fold/sheet.py
