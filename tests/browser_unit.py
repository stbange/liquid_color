"""Collect actual Clang DA counters from a separate instrumented WebAssembly application."""
import os
from pathlib import Path
import sys
from playwright.sync_api import sync_playwright

build = Path(sys.argv[2]).resolve()
notes = sorted((build/"CMakeFiles/lc_web_unit.dir/app").glob("*.gcno"))
assert notes, "missing Clang coverage notes"
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.environ.get("CHROMIUM"),
                               args=["--no-sandbox","--use-angle=swiftshader","--enable-unsafe-swiftshader"])
    page=browser.new_page(viewport={"width":390,"height":800},has_touch=True,is_mobile=True)
    page.on("console",lambda msg: print(msg.text) if msg.type in ("error","warning") else None)
    page.goto(sys.argv[1]+"?benchmark",wait_until="domcontentloaded")
    page.wait_for_function("() => window.Module && typeof Module._lc_run_web_unit === 'function' && document.getElementById('boot').hidden")
    # gcov embeds the build-machine path. Create the corresponding directories in MEMFS.
    page.evaluate("""dirs => {for(const d of dirs) Module.FS.mkdirTree(d);
        Module.studioOpen=()=>{}; Module.studioDownload=()=>{};}""",
                  [p.parent.as_posix() for p in (build/"CMakeFiles/lc_web_unit.dir").rglob("*.gcno")])
    assert page.evaluate("Module._lc_run_web_unit()")==1
    for note in notes:
        path=note.with_suffix(".gcda")
        data=page.evaluate("p => Array.from(Module.FS.readFile(p))",path.as_posix())
        path.write_bytes(bytes(data))
    browser.close()
print(f"Collected {len(notes)} WebAssembly application coverage files.")
