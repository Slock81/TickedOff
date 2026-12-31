Import("env")
import datetime
import hashlib
import os
import shutil

def archive_firmware(source, target, env):
    bin_path = str(target[0])
    if not os.path.isfile(bin_path):
        return
    repo_root = os.path.abspath(os.path.join(env.subst("$PROJECT_DIR"), ".."))
    rel_dir = os.path.join(repo_root, "releases")
    os.makedirs(rel_dir, exist_ok=True)
    ts = datetime.datetime.now().strftime("%Y-%m-%d_%H%M%S")
    dst = os.path.join(rel_dir, f"tickedoff_{ts}.bin")
    shutil.copy2(bin_path, dst)
    with open(dst, "rb") as f:
        sha = hashlib.sha256(f.read()).hexdigest().upper()
    print(f"[ARCHIVE] Saved {dst}")
    print(f"[ARCHIVE] SHA-256: {sha}")

env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", archive_firmware)
