"""Automated in-engine bird behaviour test runner.

Drives the two behaviour tests that live in Scripts/Game/Birds/GZ_BirdBehaviourTests.c:
  T0 sanity   - flying birds are measured where the camera stands
  T1 walls    - no flying bird's way goes through a building (blocked pieces per flying-bird-minute)
  T2 curiosity- every marker that invites a flock within 70 m is visited

Flow, like bird_benchmark.py's trigger path: write gz_bird_behaviour.req into the
Workbench profile folder, start Workbench Play Mode over the NET API
(EMCP_WB_EditorControl), wait for gz_bird_behaviour_result.json, print the verdict
lines from the newest script.log, exit 0 when nothing failed.

The in-game camera decides which flocks are active: park the editor camera where the
birds fly (the village) before starting, or the run reports SKIP for everything.

The static side of the tests (source wiring, Enfusion traps) is
Docs/birds/test_behaviour_wiring.sh; run it separately, it needs no Workbench.
"""
import argparse
import glob
import json
import os
import sys
import time

from bird_benchmark import call_wb

PROFILE_DIR = os.path.join(os.environ.get("USERPROFILE", ""), "Documents", "My Games", "ArmaReforgerWorkbench", "profile")
REQ_FILE = os.path.join(PROFILE_DIR, "gz_bird_behaviour.req")
RES_FILE = os.path.join(PROFILE_DIR, "gz_bird_behaviour_result.json")
LOGS_DIR = os.path.join(os.path.dirname(PROFILE_DIR), "logs")


def newest_script_log():
    logs = sorted(glob.glob(os.path.join(LOGS_DIR, "logs_*", "script.log")), key=os.path.getmtime)
    return logs[-1] if logs else None


def print_verdict_lines(log_path):
    """Print every [GZ_BirdBehaviours] line of the current run from the newest script.log."""
    if not log_path or not os.path.isfile(log_path):
        return
    with open(log_path, "r", encoding="utf-8", errors="ignore") as f:
        lines = [ln.rstrip() for ln in f if "[GZ_BirdBehaviours]" in ln]
    # the log accumulates over runs; keep the lines of the last started run
    start = 0
    for i, ln in enumerate(lines):
        if "run starts:" in ln:
            start = i
    for ln in lines[start:]:
        print("  " + ln[ln.find("[GZ_BirdBehaviours]"):])
    if not lines:
        print("  (no [GZ_BirdBehaviours] lines in the newest script.log)")


def run_behaviour_tests(host, port, window, keep_play):
    if not os.path.isdir(PROFILE_DIR):
        raise RuntimeError(f"Workbench profile folder not found: {PROFILE_DIR}")

    if os.path.isfile(RES_FILE):
        os.remove(RES_FILE)
    with open(REQ_FILE, "w", encoding="utf-8") as f:
        f.write(f"{window}\n")

    started_play = False
    try:
        # a play mode that is already running would not fire OnGameStart, so restart it
        try:
            call_wb("EMCP_WB_EditorControl", host=host, port=port, action="status")
        except Exception:
            pass
        try:
            call_wb("EMCP_WB_EditorControl", host=host, port=port, action="stop")
            time.sleep(1.5)
        except Exception:
            pass
        call_wb("EMCP_WB_EditorControl", host=host, port=port, action="play", debugMode=True, fullScreen=False)
        started_play = True
        print(f"  Play Mode started, behaviour tests run for {window} s (plus compile time)...")

        deadline = time.monotonic() + window + 240.0
        while time.monotonic() < deadline:
            time.sleep(1.0)
            if os.path.isfile(RES_FILE) and os.path.getsize(RES_FILE) > 10:
                time.sleep(0.2)
                with open(RES_FILE, "r", encoding="utf-8") as f:
                    return json.loads(f.read().strip())
        raise TimeoutError("Timed out waiting for $profile:gz_bird_behaviour_result.json "
                           "(check the Workbench script.log for errors, and that the camera stands where birds fly)")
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=5775)
    ap.add_argument("--window", type=int, default=120, help="seconds to measure, 30-600 (matches the .req file)")
    ap.add_argument("--keep-play", action="store_true")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    print("=== LIVE IN-ENGINE BIRD BEHAVIOUR TESTS ===")
    print("(park the editor camera in the village first; flocks far from the camera sleep)")
    result = run_behaviour_tests(args.host, args.port, args.window, args.keep_play)

    print("\n=== VERDICT (script.log) ===")
    print_verdict_lines(newest_script_log())

    print("\n=== RESULT ===")
    if args.json:
        print(json.dumps(result, indent=2))
    else:
        print(f"  {result['passed']} PASS, {result['failed']} FAIL, {result['skipped']} SKIP"
              f" | walls: {result['blockedFly']} flight + {result['blockedTakeoff']} takeoff blocked pieces"
              f" in {result['birdMinutes']} flying-bird-minutes, rate {result['rate']}/min")

    if result["failed"] > 0:
        sys.exit(1)
    sys.exit(0)


if __name__ == "__main__":
    main()
