"""Offline model of GZ_BirdFlock: same rules and numbers as the engine script. y is up."""
import numpy as np, sys, json
rng = np.random.default_rng(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
N = int(sys.argv[2]) if len(sys.argv) > 2 else 28
P = dict(cruise=11., vmin=6., vmax=16., k=7, see=25., sep=1.6, w_sep=16., w_ali=1.1, w_coh=0.45,
         w_goal=0.55, noise=2.2, roam=55., alt=(10., 28.), amax=11., think=0.08, slot=7.0,
         lag=1.6, climb=(1.5, 2.6), air=45., ground=30., land_r=5., land_t=1.4, react=8., share=.15, g_turn=2.5, g_start=4.5, g_break=7.)
if len(sys.argv) > 3: P.update(json.loads(sys.argv[3]))
DT = 1/60; T = 100.0
UP = np.array([0, 1., 0])
def terrain(x, z): return 3*np.sin(x*.03) + 2*np.cos(z*.04)
def slot_rand(i): return np.random.default_rng(1000+int(i))
def goal(t):
    r = slot_rand(np.floor(t/P['slot'])); a = r.uniform(0, 2*np.pi); d = P['roam']*np.sqrt(r.uniform(.1, 1))
    return np.array([d*np.cos(a), r.uniform(*P['alt']), d*np.sin(a)])
def norm(v):
    l = np.linalg.norm(v); return v/l if l > 1e-6 else v*0
class B: pass
birds = []; spots = []
for i in range(N):
    b = B()
    while True:
        a = rng.uniform(0, 6.283); d = P['land_r']*np.sqrt(rng.uniform(0, 1)); s = np.array([d*np.cos(a), 0, d*np.sin(a)])
        if all(np.linalg.norm(s-q) > .45 for q in spots): break
    s[1] = terrain(s[0], s[2]); spots.append(s)
    b.spot = s; b.pos = s.copy(); b.vel = np.zeros(3); b.acc = np.zeros(3); b.want = np.zeros(3); b.state = 'G'; b.timer = -1.; b.t = 0
    b.think = rng.uniform(0, P['think']); b.lead = rng.uniform(.15, 1.) if rng.uniform() < .7 else 1.; b.lag = rng.uniform(0, P['lag'])
    b.seed = rng.uniform(0, 1000); b.cr = P['cruise']*rng.uniform(.93, 1.07); b.landwait = rng.uniform(0, 8); b.alt = rng.uniform(-3, 3); b.climb = rng.uniform(*P['climb'])
    b.flee = np.zeros(3); b.g = 0.; b.gl = False; b.gt = rng.uniform(1, 6); b.demand = 0; birds.append(b)
def noise(s, t): return np.array([np.sin(t*.9+s)+np.sin(t*1.7+s*2.1), .5*np.sin(t*1.1+s*3.3), np.cos(t*.8+s*1.3)+np.sin(t*1.9+s*.7)])*.5
def think(b, t):
    fl = [(np.linalg.norm(o.pos-b.pos), o) for o in birds if o is not b and o.state != 'G']
    nb = sorted([x for x in fl if x[0] < P['see']], key=lambda x: x[0])[:P['k']]
    a = np.zeros(3)
    for d, o in nb:
        if d < P['sep']: a += (b.pos-o.pos)/max(d, .05)*(1-d/P['sep'])*P['w_sep']
    if b.state == 'L':
        to = b.spot-b.pos; h = np.hypot(to[0], to[2]); aim = b.spot+UP*min(h*.35, 9); to = aim-b.pos; d = np.linalg.norm(to)
        sp = 5+(b.cr-5)*min(d/30, 1); a = a*.6+(norm(to)*sp-b.vel)*2.2; b.want = lim(a, 14); return
    if nb:
        a += (np.mean([o.vel for _, o in nb], 0)-b.vel)*P['w_ali']+(np.mean([o.pos for _, o in nb], 0)-b.pos)*P['w_coh']
    g = goal(t-b.lag); to = g-b.pos; to[1] = 0
    des = norm(to)*b.cr; e = des-b.vel; e[1] = 0; a += e*P['w_goal']*b.lead
    gy = max(terrain(b.pos[0], b.pos[2]), terrain(*(b.pos+b.vel*1.2)[[0, 2]]))
    a[1] += np.clip((gy+g[1]+b.alt-b.pos[1])*.35, -2.5, 3.5)-b.vel[1]*.7
    c = centre-b.pos; c[1] = 0; far = np.linalg.norm(c); a += norm(c)*np.clip((far-14-N*.3)*.25, 0, 5)
    a += noise(b.seed, t)*P['noise']; a += norm(b.vel)*(b.cr-np.linalg.norm(b.vel))*.9; a += b.flee
    # gliding: only when little is asked of the bird, and then without thrust and with little turn
    need = np.linalg.norm(a); s = np.linalg.norm(b.vel); b.demand = need
    if b.gl and (b.gt <= 0 or need > P['g_break'] or s < b.cr*.8):
        b.gl = False; b.gt = rng.uniform(.6, 1.4)*.9*(1-P['share'])/P['share']
    elif not b.gl and b.gt <= 0 and need < P['g_start'] and b.vel[1] < .6 and s > b.cr*.93:
        b.gl = True; b.gt = rng.uniform(.5, 1.3)
    if b.g > .3:
        d = norm(b.vel); a -= d*max(a@d, 0)*b.g; a[1] = a[1]*(1-b.g)+(-1.-b.vel[1])*b.g
    b.want = lim(a, P['amax']+(P['g_turn']-P['amax'])*b.g)
def lim(a, m):
    l = np.linalg.norm(a); return a*(m/l) if l > m else a
log = []; first = None; landed_at = {}; contacts = 0; low = 0
for step in range(int(T/DT)):
    centre = np.mean([o.pos for o in birds], 0)
    t = step*DT; airborne = 3 < t < 3+P['air']
    for i, b in enumerate(birds):
        if b.state == 'G':
            if t < 40 and t > 3 and i == 0 and b.timer < 0: b.timer = .01
            if airborne and b.timer < 0 and t > 3.5+b.landwait*.3: b.timer = .01
            if b.timer >= 0:
                b.timer -= DT
                if b.timer <= 0 and t < 3+P['air']:
                    b.state = 'T'; b.t = 0; b.timer = -1; g = goal(t); h = norm(np.array([g[0]-b.pos[0], 0, g[2]-b.pos[2]])); an = rng.uniform(-.6, .6)
                    b.dir = np.array([h[0]*np.cos(an)-h[2]*np.sin(an), 0, h[0]*np.sin(an)+h[2]*np.cos(an)])
                    for o in birds:
                        if o.state == 'G' and o.timer < 0 and np.linalg.norm(o.pos-b.pos) < 3.5 and rng.uniform() < .9: o.timer = rng.uniform(.08, .5)
        elif b.state == 'T':
            b.t += DT
            if b.t > .12: b.vel += (b.dir*7+UP*4.2-b.vel)*(1-np.exp(-DT*2.2))
            b.pos = b.pos+b.vel*DT
            if b.t > b.climb: b.state = 'F'
        elif b.state in 'FL' :
            b.think -= DT
            if b.think <= 0: b.think += P['think']; think(b, t)
            b.gt -= DT; b.g += ((1. if b.gl and b.state == 'F' else 0.)-b.g)*(1-np.exp(-DT*7))
            b.acc += (b.want-b.acc)*(1-np.exp(-DT*P['react'])); b.vel = b.vel+b.acc*DT; s = np.linalg.norm(b.vel)
            lo = P['vmin'] if b.state == 'F' else 2.
            b.vel *= np.clip(s, lo, P['vmax'])/max(s, .01); b.pos = b.pos+b.vel*DT
            gy = terrain(b.pos[0], b.pos[2])
            if b.pos[1] < gy+1.2 and b.state == 'F': b.pos[1] += (gy+1.2-b.pos[1])*min(1, DT*6); b.vel[1] = max(b.vel[1], .5)
            if b.state == 'F' and t > 3+P['air']+b.landwait: b.state = 'L'
            if b.state == 'L':
                d = np.linalg.norm(b.spot-b.pos)
                if d < max(2.5, np.linalg.norm(b.vel)*P['land_t']*.55): b.state = 'H'; b.t = 0; b.p0 = b.pos.copy(); b.v0 = b.vel*P['land_t']
        elif b.state == 'H':
            b.t += DT; u = min(b.t/P['land_t'], 1); o = b.pos.copy()
            b.pos = (2*u**3-3*u*u+1)*b.p0+(u**3-2*u*u+u)*b.v0+(-2*u**3+3*u*u)*b.spot+(u**3-u*u)*np.array([0, -.4, 0])*P['land_t']
            b.vel = (b.pos-o)/DT
            if u >= 1: b.state = 'G'; b.vel = np.zeros(3); landed_at[i] = t
    if step % 6 == 0: log.append(([b.pos.copy() for b in birds], [b.vel.copy() for b in birds], [b.state for b in birds], [b.g for b in birds]))
X = np.array([l[0] for l in log]); V = np.array([l[1] for l in log]); S = np.array([l[2] for l in log]); G = np.array([l[3] for l in log]); tt = np.arange(len(log))*.1
sel = [i for i in range(len(log)) if (S[i] == 'F').all()]
nn = []; pol = []; ext = []; near = []; clr = []
for i in sel:
    D = np.linalg.norm(X[i][:, None]-X[i][None], axis=2)+np.eye(N)*99; nn.append(np.median(D.min(1))); near.append(D.min()); ext.append(np.linalg.norm(X[i]-X[i].mean(0), axis=1).max())
    u = V[i]/np.linalg.norm(V[i], axis=1)[:, None]; pol.append(np.linalg.norm(u.mean(0))); clr.append((X[i][:, 1]-terrain(X[i][:, 0], X[i][:, 2])).min())
def knn(i):
    D = np.linalg.norm(X[i][:, None]-X[i][None], axis=2)+np.eye(N)*99; return [set(np.argsort(r)[:5]) for r in D]
keep = np.mean([np.mean([len(a & b)/5 for a, b in zip(knn(i), knn(i+50))]) for i in sel[:-50:20]]) if len(sel) > 60 else -1
A = np.linalg.norm(np.diff(V, axis=0), axis=2)/.1
print(f"N={N} all-flying {len(sel)*.1:.0f}s | nearest {np.median(nn):.2f} m, closest ever {min(near):.2f} | extent {np.percentile(ext,10):.1f}-{np.percentile(ext,90):.1f} m | "
      f"alignment {np.percentile(pol,10):.2f}-{np.percentile(pol,90):.2f} | clearance {min(clr):.1f} m | same 5 neighbours after 5 s {keep*100:.0f}% | speed {np.linalg.norm(V[sel],axis=2).min():.1f}-{np.linalg.norm(V[sel],axis=2).max():.1f} | "
      f"landed {len(landed_at)}/{N} by {max(landed_at.values()) if landed_at else -1:.0f}s first {min(landed_at.values()) if landed_at else -1:.0f}s")
g = G[sel][1:]; acc = np.linalg.norm(np.diff(V[sel], axis=0), axis=2)/.1; ok = np.diff(np.array(sel)) == 1; g = g[ok]; acc = acc[ok]
print(f"   gliding {np.mean(g>.5)*100:.0f}% of the time | turn and thrust while gliding: 95% below {np.percentile(acc[g>.9],95) if (g>.9).any() else -1:.1f} m/s2, while flapping {np.percentile(acc[g<.1],95):.1f} m/s2 | both wings states in the flock at once {np.mean((g>.5).any(1))*100:.0f}% of frames")
if len(sys.argv) > 4: np.savez(sys.argv[4], X=X, V=V, S=S)
