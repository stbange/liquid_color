"""Stage editable relative files in both a native distribution and a Pages artifact."""
import json
from pathlib import Path
import shutil
import sys

root, out, sdl, lua, nuklear = map(Path, sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)
for directory in ("scripts", "assets"):
    shutil.copytree(root / directory, out / directory, dirs_exist_ok=True)
files = ["scripts/studio.lua", "assets/shaders/studio.vert", "assets/shaders/studio.frag",
         "assets/fonts/DM-Sans.ttf", "assets/fonts/Instrument-Serif.ttf",
         "assets/papers/cotton.png", "assets/sounds/contact.wav"]
(out / "content.json").write_text(json.dumps({"api": 1, "files": files}, indent=2))
for file in ("index.html", "studio.css", "shell.js"):
    if (root / "web" / file).is_file():
        shutil.copy2(root / "web" / file, out / file)
shutil.copy2(root / "LICENSE", out / "LICENSE")
notices = out / "licenses"
notices.mkdir(exist_ok=True)
for src, name in [(sdl / "LICENSE.txt", "SDL.txt"), (lua / "doc/readme.html", "Lua.html"),
                  (nuklear / "LICENSE", "Nuklear.txt")]:
    if src.is_file():
        shutil.copy2(src, notices / name)
