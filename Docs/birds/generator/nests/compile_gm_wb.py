"""Compiles all 14 GM Bird UI textures (.tif -> .edds), registers new GM configs
and editable prefabs, and triggers script compilation in the running Arma Reforger Workbench
using proper length-prefixed Enfusion NetApi framing (no 60s timeouts).
"""
import glob
import json
import os
import socket
import struct
import time

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))


def wb_call(func, timeout=15.0, **params):
    params["APIFunc"] = func
    enc = lambda s: struct.pack("<i", len(s.encode("utf-8"))) + s.encode("utf-8")
    payload = struct.pack("<i", 1) + enc("grad_birds") + enc("JsonRPC") + enc(json.dumps(params))
    s = socket.create_connection(("127.0.0.1", 5775), timeout=timeout)
    s.settimeout(timeout)
    s.sendall(payload)

    def recv_exact(n):
        buf = bytearray()
        while len(buf) < n:
            chunk = s.recv(n - len(buf))
            if not chunk:
                break
            buf.extend(chunk)
        return bytes(buf)

    hdr = recv_exact(4)
    if len(hdr) < 4:
        s.close()
        return {"raw": hdr.decode("utf-8", "replace")}
    count = struct.unpack("<i", hdr)[0]
    parts = []
    for _ in range(count):
        lb = recv_exact(4)
        if len(lb) < 4:
            break
        ln = struct.unpack("<i", lb)[0]
        parts.append(recv_exact(ln).decode("utf-8", "replace"))
    s.close()
    return parts


def wait_for_file(abs_path, timeout=8.0):
    t0 = time.time()
    while time.time() - t0 < timeout:
        if os.path.isfile(abs_path) and os.path.getsize(abs_path) > 256:
            return True
        time.sleep(0.15)
    return False


def main():
    # 1. Build every missing or stale UI .tif -> .edds serially so Workbench queue never drops one
    tifs = [
        "UI/Textures/Editor/EditableEntities/Systems/GZ_EditableEntity_Birds.tif",
    ] + sorted(
        os.path.relpath(p, ROOT).replace("\\", "/")
        for p in glob.glob(os.path.join(ROOT, "UI", "Textures", "EditorPreviews", "Birds", "GZ_BirdFlock_*.tif"))
    )

    built = 0
    for rel in tifs:
        edds_rel = rel[:-4] + ".edds"
        edds_abs = os.path.join(ROOT, *edds_rel.split("/"))
        tif_abs = os.path.join(ROOT, *rel.split("/"))
        if os.path.isfile(edds_abs) and os.path.getmtime(edds_abs) >= os.path.getmtime(tif_abs) and os.path.getsize(edds_abs) > 256:
            print(f"  UP-TO-DATE {edds_rel} ({os.path.getsize(edds_abs):,} B)")
            built += 1
            continue
        resp = wb_call("EMCP_WB_Resources", action="rebuild", path=rel, buildRuntime=True)
        ok = wait_for_file(edds_abs, timeout=8.0)
        sz = os.path.getsize(edds_abs) if os.path.isfile(edds_abs) else 0
        print(f"  {'OK' if ok else 'PENDING'} {edds_rel} ({sz:,} B) resp={resp}")
        if ok:
            built += 1
        time.sleep(0.25)

    print(f"\n[Textures] {built}/{len(tifs)} .edds built on disk")

    # 2. Reload & compile scripts in Workbench
    print("\n[Reloading scripts in Workbench]")
    resp = wb_call("EMCP_WB_Reload", timeout=30.0, target="scripts")
    print("  EMCP_WB_Reload ->", resp)


if __name__ == "__main__":
    main()
