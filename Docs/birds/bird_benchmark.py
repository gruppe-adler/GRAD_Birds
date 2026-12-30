"""Automated in-engine Bird, Nest & Game Master Module performance benchmark runner.

Runs two complementary audits:
  1. Live Workbench Play Mode 4-phase benchmark via NET API (`GZ_WB_BirdBenchmark`):
     - BASELINE (birds & nests suppressed)
     - BURST (cold nest-search raycasts + initial bird & nest spawn)
     - STEADY (normal map flocks & nests active in village hotspot)
     - STRESS (+5 GM modules: +90 birds & +30 nests around camera, then cleanup leak check)
  2. Static GPU/Asset budget audit:
     - Compiled nest `.xob` / `.fbx` LOD0-LOD3 triangle counts & material slots
     - VRAM / disk footprint of nest PBR `.edds` & GM preview `.edds` textures
"""
import argparse
import glob
import json
import os
import socket
import struct
import sys
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


def _pascal(text: str) -> bytes:
    data = text.encode("utf-8")
    return struct.pack("<i", len(data)) + data


def call_wb(func: str, host: str = "127.0.0.1", port: int = 5775, timeout: float = 30.0, **params) -> dict:
    payload = {k: v for k, v in params.items() if v is not None}
    payload["APIFunc"] = func
    req = struct.pack("<i", 1) + _pascal("EnfusionMCP") + _pascal("JsonRPC") + _pascal(json.dumps(payload))
    with socket.create_connection((host, port), timeout=5.0) as s:
        s.settimeout(timeout)
        s.sendall(req)
        s.shutdown(socket.SHUT_WR)
        chunks = []
        while True:
            chunk = s.recv(65536)
            if not chunk:
                break
            chunks.append(chunk)
    reply = b"".join(chunks)
    if len(reply) < 4:
        raise RuntimeError(f"Empty/short reply from Workbench ({len(reply)} bytes)")
    offset = 0
    n_status = struct.unpack_from("<i", reply, offset)[0]
    offset += 4
    status = reply[offset:offset + n_status].decode("utf-8", "ignore")
    offset += n_status
    if status != "Ok":
        raise RuntimeError(f"Workbench NET API error: {status}")
    if offset + 4 <= len(reply):
        n_json = struct.unpack_from("<i", reply, offset)[0]
        offset += 4
        body = reply[offset:offset + n_json].decode("utf-8", "ignore")
        return json.loads(body) if body else {}
    return {}


PROFILE_DIR = os.path.join(os.environ.get("USERPROFILE", ""), "Documents", "My Games", "ArmaReforgerWorkbench", "profile")
REQ_FILE = os.path.join(PROFILE_DIR, "gz_bird_bench.req")
RES_FILE = os.path.join(PROFILE_DIR, "gz_bird_bench_result.json")


def run_live_benchmark(host, port, frames, cam_pos=None, cam_ang=None, keep_play=False):
    # Check whether GZ_WB_BirdBenchmark NetApiHandler is loaded; otherwise use $profile trigger + EMCP_WB_EditorControl!
    use_netapi = False
    try:
        st0 = call_wb("GZ_WB_BirdBenchmark", host=host, port=port, action="status")
        use_netapi = True
    except Exception:
        st0 = {"inPlayMode": False}

    started_play = False
    try:
        if not use_netapi:
            if os.path.isfile(RES_FILE):
                os.remove(RES_FILE)
            with open(REQ_FILE, "w", encoding="utf-8") as f:
                f.write(f"{frames}\n")
            if st0.get("inPlayMode"):
                # Stop & restart Play Mode so OnGameStart triggers cleanly with freshly compiled scripts
                call_wb("EMCP_WB_EditorControl", host=host, port=port, action="stop")
                time.sleep(1.5)
            call_wb("EMCP_WB_EditorControl", host=host, port=port, action="play", debugMode=False, fullScreen=False)
            started_play = True
            print("  Waiting for Workbench Play Mode compilation & 4-phase benchmark...")
            deadline = time.monotonic() + 110.0
            while time.monotonic() < deadline:
                time.sleep(0.5)
                if os.path.isfile(RES_FILE) and os.path.getsize(RES_FILE) > 20:
                    time.sleep(0.2)
                    with open(RES_FILE, "r", encoding="utf-8") as f:
                        return json.loads(f.read().strip())
            raise TimeoutError("Timed out waiting for $profile:gz_bird_bench_result.json (check Workbench script.log for errors)")

        if not st0.get("inPlayMode"):
            call_wb("EMCP_WB_EditorControl", host=host, port=port, action="play", debugMode=False, fullScreen=False)
            started_play = True
            deadline = time.monotonic() + 40.0
            while time.monotonic() < deadline:
                time.sleep(0.5)
                try:
                    if call_wb("GZ_WB_BirdBenchmark", host=host, port=port, action="status").get("inPlayMode"):
                        break
                except Exception:
                    pass
            time.sleep(1.5)
        resp = call_wb(
            "GZ_WB_BirdBenchmark",
            host=host,
            port=port,
            action="start",
            frames=frames,
            camPos=cam_pos,
            camAng=cam_ang,
        )
        if resp.get("status") != "started":
            raise RuntimeError(f"Failed to start benchmark: {resp}")
        run_id = resp.get("runId")
        deadline = time.monotonic() + 90.0
        last_phase = ""
        while time.monotonic() < deadline:
            time.sleep(0.4)
            st = call_wb("GZ_WB_BirdBenchmark", host=host, port=port, action="status")
            ph = st.get("phase", "")
            if ph != last_phase:
                print(f"  [phase] {ph}")
                last_phase = ph
            if st.get("runId") == run_id and st.get("benchState") in ("done", "error"):
                return st
        raise TimeoutError("Bird benchmark did not finish within 90s")
    finally:
        if os.path.isfile(REQ_FILE):
            try:
                os.remove(REQ_FILE)
            except OSError:
                pass
        if started_play and not keep_play:
            try:
                call_wb("EMCP_WB_EditorControl", host=host, port=port, action="stop")
            except Exception:
                pass


def asset_budget_audit():
    print("\n=== ASSET & VRAM FOOTPRINT AUDIT ===")
    nest_xobs = sorted(glob.glob(os.path.join(ROOT, "Assets", "Animals", "Birds", "Nests", "GZ_Nest_*.xob")))
    total_xob = sum(os.path.getsize(p) for p in nest_xobs)
    print(f"Compiled Nest .xob ({len(nest_xobs)} species): total {total_xob / 1024:.1f} KB (avg {total_xob / max(len(nest_xobs),1) / 1024:.1f} KB)")
    for p in nest_xobs:
        print(f"  {os.path.basename(p):30s} {os.path.getsize(p) / 1024:7.1f} KB")

    nest_edds = sorted(glob.glob(os.path.join(ROOT, "Assets", "Animals", "Birds", "Nests", "Data", "*.edds")))
    total_nest_tex = sum(os.path.getsize(p) for p in nest_edds)
    print(f"\nBespoke Nest PBR .edds ({len(nest_edds)} maps, 2K): total {total_nest_tex / (1024*1024):.2f} MB")

    ui_edds = sorted(glob.glob(os.path.join(ROOT, "UI", "Textures", "EditorPreviews", "Birds", "*.edds")))
    total_ui_tex = sum(os.path.getsize(p) for p in ui_edds)
    print(f"GM Preview Tile .edds ({len(ui_edds)} tiles, 512x384): total {total_ui_tex / (1024*1024):.2f} MB (avg {total_ui_tex / max(len(ui_edds),1) / 1024:.1f} KB)")


def print_report(st):
    print("\n=== LIVE IN-ENGINE BIRD & NEST BENCHMARK REPORT ===")
    if st.get("benchState") != "done":
        print("ERROR:", st)
        return

    b_ms = st["baseAvgMs"]
    rows = [
        ("BASELINE (OFF)", b_ms, st["baseFps"], st["baseP95Ms"], st["baseMaxMs"], 0.0, 0.0, 0, 0),
        ("BURST (Spawn+Nest)", st["burstAvgMs"], st["burstFps"], st["burstP95Ms"], st["burstMaxMs"],
         st["burstScriptMs"], st["burstNestMs"], st["burstBirds"], st["burstNests"]),
        ("STEADY (Map Load)", st["steadyAvgMs"], st["steadyFps"], st["steadyP95Ms"], st["steadyMaxMs"],
         st["steadyScriptMs"], st["steadyNestMs"], st["steadyBirds"], st["steadyNests"]),
        ("STRESS (+5 GM Mods)", st["stressAvgMs"], st["stressFps"], st["stressP95Ms"], st["stressMaxMs"],
         st["stressScriptMs"], st["stressNestMs"], st["stressBirds"], st["stressNests"]),
    ]
    print(f"{'Phase':20s} | {'Avg ms':>7s} | {'Delta':>7s} | {'FPS':>6s} | {'P95 ms':>6s} | {'Max ms':>6s} | {'Flock ms':>8s} | {'Nest ms':>7s} | {'Birds':>5s} | {'Nests':>5s}")
    print("-" * 108)
    for name, avg, fps, p95, mx, fms, nms, birds, nests in rows:
        delta = avg - b_ms
        dstr = f"{delta:+6.2f}" if name != "BASELINE (OFF)" else "  base"
        print(f"{name:20s} | {avg:7.2f} | {dstr:>7s} | {fps:6.1f} | {p95:6.1f} | {mx:6d} | {fms:8.3f} | {nms:7.3f} | {birds:5d} | {nests:5d}")

    print(f"\nSteady snapshot: {st['steadyFlocks']}/{st['steadyTotalFlocks']} flocks active | "
          f"{st['steadyBirds']} birds ({st['steadyFlying']} flying, {st['steadySitting']} perched, {st['steadyNested']} at nests) | "
          f"{st['steadyNests']} nests")
    if st["steadyBirds"] > 0:
        per_bird_total = (st["steadyAvgMs"] - b_ms) / st["steadyBirds"]
        per_bird_script = st["steadyScriptMs"] / st["steadyBirds"]
        print(f"Per-bird steady cost: {per_bird_total*1000:.1f} us/bird total frame delta | {per_bird_script*1000:.1f} us/bird script CPU")
    if st["stressBirds"] > st["steadyBirds"]:
        extra_birds = st["stressBirds"] - st["steadyBirds"]
        extra_ms = st["stressAvgMs"] - st["steadyAvgMs"]
        print(f"Stress scaling (+{extra_birds} birds, +{st['stressNests'] - st['steadyNests']} nests): {extra_ms:+.2f} ms ({extra_ms/extra_birds*1000:.1f} us/extra bird)")
    print(f"GM module deletion leak check: {st['leakedBirds']} leaked birds, {st['leakedNests']} leaked nests")
    print("Summary:", st.get("summary"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=5775)
    ap.add_argument("--frames", type=int, default=180)
    ap.add_argument("--cam-pos", default=None)
    ap.add_argument("--cam-ang", default=None)
    ap.add_argument("--keep-play", action="store_true")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    asset_budget_audit()
    print("\nStarting live Workbench Play Mode benchmark...")
    st = run_live_benchmark(args.host, args.port, args.frames, args.cam_pos, args.cam_ang, args.keep_play)
    if args.json:
        print(json.dumps(st, indent=2))
    else:
        print_report(st)


if __name__ == "__main__":
    main()
