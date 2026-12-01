"""Package the distributable binary and loose content, preserving Unix execute permissions."""
from pathlib import Path
from sys import argv
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(argv[1])
with ZipFile(argv[2], "w", ZIP_DEFLATED) as out:
    for file in sorted(root.rglob("*")):
        relative = file.relative_to(root)
        if file.is_file() and (relative.parts[0] in {"assets", "scripts", "licenses"} or
                               relative.as_posix() in {"liquid_color", "liquid_color.exe", "content.json", "LICENSE"}):
            out.write(file, relative)
