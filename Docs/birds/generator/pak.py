"""PAC1 reader.  usage: pak.py list <regex> | pak.py get <regex> <outdir> | pak.py grep <path-regex> <text-regex>"""
import sys, os, re, struct, zlib, glob
ROOTS = [r"C:/SteamLibrary/steamapps/common/Arma Reforger/addons",
         r"C:/SteamLibrary/steamapps/common/Arma Reforger Tools/Workbench/addons"]

def paks():
    only = os.environ.get('PAKS')
    for r in ROOTS:
        for q in sorted(glob.glob(r + "/**/*.pak", recursive=True)):
            if not only or re.search(only, q.replace('\\','/')): yield q

def index(p):
    f = open(p, "rb")
    hd = f.read(12)
    if hd[:4] != b"FORM": return
    size = os.path.getsize(p); pos = 12
    while pos < size - 8:
        f.seek(pos); tag = f.read(4); n = struct.unpack(">I", f.read(4))[0]
        if tag == b"FILE":
            d = f.read(n); break
        pos += 8 + n
    else: return
    i = 0; out = []
    def node(i, path):
        kind, ln = d[i], d[i+1]; name = d[i+2:i+2+ln].decode("utf8", "replace"); i += 2 + ln
        full = path + "/" + name if path else name
        if kind == 0:
            c = struct.unpack_from("<I", d, i)[0]; i += 4
            for _ in range(c): i = node(i, full)
        else:
            off, ps, us, _, fl, _ = struct.unpack_from("<6I", d, i); i += 24
            out.append((full, off, ps, us))
        return i
    sys.setrecursionlimit(10000)
    node(0, "")
    for o in out: yield (p,) + o

def read(p, off, ps, us):
    with open(p, "rb") as f:
        f.seek(off); b = f.read(ps)
    if ps != us:
        try: b = zlib.decompress(b)
        except zlib.error: pass
    return b

if __name__ == "__main__":
    cmd, rx = sys.argv[1], re.compile(sys.argv[2], re.I)
    trx = re.compile(sys.argv[3].encode(), re.I) if cmd == "grep" else None
    for p in paks():
        for p, n, off, ps, us in index(p):
            if not rx.search(n): continue
            if cmd == "list": print(os.path.relpath(p, "C:/SteamLibrary/steamapps/common").replace("\\", "/"), n, us)
            elif cmd == "get":
                t = os.path.join(sys.argv[3], os.path.basename(os.path.dirname(p)) + "_" + os.path.basename(p)[:-4], n.lstrip("/"))
                os.makedirs(os.path.dirname(t), exist_ok=True); open(t, "wb").write(read(p, off, ps, us)); print(t, us)
            else:
                b = read(p, off, ps, us)
                for k, l in enumerate(b.split(b"\n"), 1):
                    if trx.search(l): print(f"{os.path.basename(p)}:{n}:{k}: {l.strip()[:200].decode('utf8','replace')}")
