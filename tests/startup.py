"""Exercise startup at a relocated content root, including failures before the main loop."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory(dir=sys.argv[2]) as temp:
    root = Path(temp)
    app = root / exe.name
    shutil.copy2(exe, app)
    for folder in ["assets","scripts"]:
        shutil.copytree(exe.parent / folder, root / folder)
    user = root / "user"
    user.mkdir()
    env = dict(os.environ, LC_TEST_STORAGE=str(user)+os.sep, SDL_AUDIO_DRIVER="dummy")
    def expect_failure(reason, overrides=None):
        completed = subprocess.run([app], env=env | (overrides or {}),capture_output=True,timeout=12)
        if completed.returncode != 1:
            raise RuntimeError(f"{reason} returned {completed.returncode}: {completed.stderr!r}")
    expect_failure("unavailable video", {"SDL_VIDEO_DRIVER":"lc-missing-driver"})
    files = [("scripts/studio.lua",b"return false"),("assets/shaders/studio.frag",b"bad shader"),
             ("assets/shaders/studio.vert",None),("assets/papers/cotton.png",None)]
    for name, substitute in files:
        target = root / name
        original = target.read_bytes()
        if substitute is None: target.unlink()
        else: target.write_bytes(substitute)
        expect_failure(name)
        target.write_bytes(original)
print("Relocated startup rejects missing and invalid required content.")
