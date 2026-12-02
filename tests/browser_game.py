"""Exercise the shipped canvas, native transfer format, file chooser, and durable browser storage."""
import argparse
import json
import os
from pathlib import Path
import subprocess
from playwright.sync_api import sync_playwright

parser = argparse.ArgumentParser()
parser.add_argument("url")
parser.add_argument("--transfer", type=Path)
parser.add_argument("--output", type=Path, default=Path("test-results/browser"))
parser.add_argument("--public", action="store_true")
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)

def metric(page, i):
    return page.evaluate("(i) => Module._lc_browser_metric(i)", i)

def wait_metric(page, i, op, value):
    page.wait_for_function("() => Module._lc_browser_metric(%d) %s %s" % (i, op, value),timeout=15000)

def frames(page):
    page.evaluate("() => new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)))")

def click(page, x, y):
    page.mouse.move(x, y)
    frames(page)
    page.mouse.down()
    frames(page)
    page.mouse.up()
    frames(page)

def stroke(page, start=.28):
    x,y,w,h=[metric(page,i) for i in [7,8,9,10]]
    page.mouse.move(x+w*start,y+h*.47)
    page.mouse.down()
    for i in range(1,11):
        page.mouse.move(x+w*(start+i*.016),y+h*(.47+.001*i*i))
        page.wait_for_timeout(20)
    page.mouse.up()
    page.wait_for_timeout(100)

def opened(page):
    page.goto(args.url,wait_until="domcontentloaded")
    page.wait_for_function("() => window.Module && typeof Module._lc_browser_metric === 'function' && document.getElementById('boot').hidden",timeout=60000)

def menu(page):
    click(page,1119,30)
    wait_metric(page,14,"==",1)

def select_file(page, position, path):
    with page.expect_file_chooser(timeout=8000) as info:
        click(page,*position)
    info.value.set_files(path)
    page.wait_for_timeout(180)

def export_pngs(page, prefix, width, open_menu, press):
    images=[]
    for offset, name in [(230,"clean"),(80,"lit")]:
        open_menu()
        with page.expect_download() as downloaded:
            press(page.viewport_size["width"]-offset,377)
        path=args.output/(prefix+name+".png")
        downloaded.value.save_as(path)
        raw=path.read_bytes()
        assert raw[:8]==b'\x89PNG\r\n\x1a\n' and int.from_bytes(raw[16:20],'big')==width
        images.append(raw)
    assert images[0]!=images[1]

def desktop(browser):
    context=browser.new_context(viewport={"width":1160,"height":780},accept_downloads=True)
    page=context.new_page()
    errors=[]
    page.on("pageerror",lambda e: errors.append(str(e)))
    opened(page)
    frames(page)
    assert metric(page,5)==0 and metric(page,6)==0
    before=metric(page,2)
    stroke(page)
    wait_metric(page,3,">=",1)
    assert metric(page,2)>before
    page.screenshot(path=args.output/"writing.png")
    if args.public:
        click(page,1002,93)
        wait_metric(page,19,"==",2)
        stroke(page,.55)
        wait_metric(page,26,">",.01)
        page.screenshot(path=args.output/"public-acrylic.png")
        assert not errors, errors
        context.close()
        return
    page.keyboard.press("Control+z")
    wait_metric(page,3,"==",0)
    page.keyboard.press("Control+y")
    wait_metric(page,3,"==",1)
    click(page,957,254)
    wait_metric(page,11,"==",1.1)
    click(page,997,475)
    wait_metric(page,6,"==",1)
    page.keyboard.press("Control+s")
    page.wait_for_timeout(450)
    written=metric(page,2)
    page.reload()
    page.wait_for_function("() => document.getElementById('boot').hidden")
    assert abs(metric(page,2)-written)<1e-8 and metric(page,11)==1.1
    if args.transfer:
        transfer=args.transfer.resolve()
        project=args.output/"native.lcw"
        subprocess.run([transfer,"write",project],check=True)
        menu(page)
        select_file(page,(940,314),project)
        wait_metric(page,11,"==",.72)
        assert metric(page,1)==73 and metric(page,12)==1
        stroke(page,.55)
        menu(page)
        with page.expect_download() as downloaded: click(page,1075,314)
        project=args.output/"returned.lcw"
        downloaded.value.save_as(project)
        subprocess.run([transfer,"verify",project],check=True)
    # A fourth local ink, modified nib and paper grain survive a reload.
    local=args.output/"field.lua"
    source=Path(__file__).resolve().parents[1]/"scripts/studio.lua"
    pack=source.read_text().replace('id = "studio"','id = "field"').replace("tip=0.48","tip=0.61")
    pack=pack.replace('id="vellum"', 'tile={'+','.join(['156']*64)+'}, id="vellum"')
    pack = pack.replace("return {", "local pack = {", 1)
    pack += '\npack.inks[#pack.inks+1] = {id="umber", name="Umber dye", color=1, values={stain=0.15}}\nreturn pack\n'
    local.write_text(pack)
    menu(page)
    select_file(page,(1010,475),local)
    wait_metric(page,11,"==",.61)
    click(page,1085,352)
    wait_metric(page,16,"==",1)
    page.keyboard.press("Control+s")
    page.wait_for_timeout(600)
    page.reload()
    page.wait_for_function("() => document.getElementById('boot').hidden")
    wait_metric(page,11,"==",.61)
    wait_metric(page,16,"==",1)
    assert page.evaluate("new TextDecoder().decode(Module.FS.readFile('/user/current.lcw')).includes('umber')")
    # Writing before a resize used to leave the compact header unable to receive clicks.
    stroke(page)
    page.set_viewport_size({"width":420,"height":780})
    wait_metric(page,5,"==",1)
    click(page,378,30)
    wait_metric(page,13,"==",1)
    click(page,378,30)
    wait_metric(page,13,"==",0)
    page.set_viewport_size({"width":1160,"height":780})
    wait_metric(page,5,"==",0)
    export_pngs(page, "", 2048, lambda: menu(page), lambda x,y: click(page,x,y))
    # Load a wet watercolor, edit the sheet, and let the native reader verify its quantities.
    click(page,1085,93)
    wait_metric(page,19,"==",1)
    click(page,947,378)
    click(page,1016,316)
    wait_metric(page,16,"==",1)
    stroke(page,.2)
    wait_metric(page,21,">",.02)
    if metric(page,12):
        menu(page)
        click(page,940,216)
        wait_metric(page,12,"==",0)
    wait_metric(page,24,">",0)
    click(page,1010,513)
    wait_metric(page,25,"==",1)
    x,y,w,h=[metric(page,i) for i in [7,8,9,10]]
    click(page,x+w*.29,y+h*.51)
    wait_metric(page,25,"==",0)
    page.keyboard.press("Control+s")
    page.wait_for_timeout(500)
    page.reload()
    page.wait_for_function("() => document.getElementById('boot').hidden")
    wait_metric(page,19,"==",1)
    wait_metric(page,21,">",.02)
    page.screenshot(path=args.output/"watercolor.png")
    if args.transfer:
        menu(page)
        with page.expect_download() as downloaded: click(page,1075,314)
        project=args.output/"wash.lcw"
        downloaded.value.save_as(project)
        subprocess.run([transfer,"verify-wash",project],check=True)
        project=args.output/"native-materials.lcw"
        subprocess.run([transfer,"write-materials",project],check=True)
        menu(page)
        select_file(page,(940,314),project)
        wait_metric(page,1,"==",32)
        assert metric(page,19) and metric(page,23)>0 and metric(page,12)
        stroke(page,.62)
        menu(page)
        with page.expect_download() as downloaded: click(page,1075,314)
        returned=args.output/"returned-materials.lcw"
        downloaded.value.save_as(returned)
        subprocess.run([transfer,"verify-materials",returned],check=True)
    export_pngs(page, "wash-", 2048, lambda: menu(page), lambda x,y: click(page,x,y))
    click(page,1002,93)
    wait_metric(page,19,"==",2)
    click(page,945,342)
    stroke(page,.50)
    wait_metric(page,26,">",.01)
    if args.transfer:
        source=args.output/"native-acrylic.lcw"
        subprocess.run([transfer,"write-acrylic",source],check=True)
        menu(page)
        select_file(page,(940,314),source)
        wait_metric(page,1,"==",9000)
        assert metric(page,19)==2 and metric(page,12) and metric(page,29)==.68
        stroke(page,.62)
        menu(page)
        with page.expect_download() as downloaded: click(page,1075,314)
        returned=args.output/"returned-acrylic.lcw"
        downloaded.value.save_as(returned)
        subprocess.run([transfer,"verify-acrylic",returned],check=True)
    export_pngs(page, "acrylic-",2048,lambda: menu(page),lambda x,y: click(page,x,y))
    page.screenshot(path=args.output/"acrylic.png")
    assert not errors, errors
    benchmark(page,"desktop","acrylic")
    context.close()

def benchmark(page, name, medium):
    page.goto(args.url+"?benchmark="+medium,wait_until="domcontentloaded")
    report=page.locator("#benchReport")
    report.wait_for(state="visible",timeout=300000)
    data=json.loads(report.inner_text())
    assert data[medium] and len(data["cases"])==2 and all(r["p95_ms"]>0 and r["simulation_ticks"]>0 and r["wasm_heap_bytes"]>0 for r in data["cases"])
    (args.output/(name+"-"+medium+"-frame-times.json")).write_text(json.dumps(data,indent=2))

def touchscreen(browser):
    context=browser.new_context(viewport={"width":390,"height":844},is_mobile=True,has_touch=True,device_scale_factor=2)
    page=context.new_page();opened(page)
    assert metric(page,5)==1 and metric(page,17)==1024
    cdp=context.new_cdp_session(page)
    def touch(kind,points):
        cdp.send("Input.dispatchTouchEvent",{"type":kind,"touchPoints":[{"x":x,"y":y,"id":n} for n,x,y in points]})
        frames(page)
    touch("touchStart",[(0,100,390)])
    touch("touchMove",[(0,140,399)])
    touch("touchEnd",[])
    assert metric(page,3)==1 and metric(page,2)>0
    mass=metric(page,2)
    touch("touchStart",[(1,110,400)])
    touch("touchStart",[(1,110,400),(2,195,400)])
    touch("touchMove",[(1,90,405),(2,245,405)])
    touch("touchEnd",[])
    assert metric(page,4)>1.2 and abs(metric(page,2)-mass)<1e-8
    touch("touchStart",[(3,350,28)]);touch("touchEnd",[])
    wait_metric(page,13,"==",1)
    page.screenshot(path=args.output/"touch.png")
    def tap(x,y):
        touch("touchStart",[(17,x,y)])
        touch("touchEnd",[])
    tap(305,93)
    wait_metric(page,19,"==",1)
    tap(214,316)
    wait_metric(page,16,"==",1)
    tap(136,378)
    tap(350,28)
    wait_metric(page,13,"==",0)
    x,y,w,h=[metric(page,i) for i in [7,8,9,10]]
    touch("touchStart",[(18,x+.44*w,y+.53*h)])
    touch("touchMove",[(18,x+.68*w,y+.58*h)])
    touch("touchEnd",[])
    wait_metric(page,21,">",.01)
    tap(284,28)
    wait_metric(page,14,"==",1)
    tap(171,134)
    wait_metric(page,14,"==",0)
    page.wait_for_timeout(500)
    page.reload()
    page.wait_for_function("() => document.getElementById('boot').hidden")
    wait_metric(page,19,"==",1)
    wait_metric(page,21,">",.01)
    page.screenshot(path=args.output/"touch-watercolor.png")
    if not args.public:
        export_pngs(page, "touch-wash-", 1024, lambda: tap(284,28), tap)
        benchmark(page,"touch","watercolor")
        page.goto(args.url,wait_until="domcontentloaded")
        page.wait_for_function("() => document.getElementById('boot').hidden")
    tap(350,28)
    wait_metric(page,13,"==",1)
    tap(197,93)
    wait_metric(page,19,"==",2)
    tap(350,28)
    wait_metric(page,13,"==",0)
    x,y,w,h=[metric(page,i) for i in [7,8,9,10]]
    touch("touchStart",[(20,x+.32*w,y+.44*h)])
    touch("touchMove",[(20,x+.53*w,y+.50*h)])
    touch("touchEnd",[])
    wait_metric(page,26,">",.01)
    tap(284,28); tap(171,134)
    wait_metric(page,14,"==",0)
    page.wait_for_timeout(500)
    page.reload()
    page.wait_for_function("() => document.getElementById('boot').hidden")
    wait_metric(page,19,"==",2)
    wait_metric(page,26,">",.01)
    page.screenshot(path=args.output/"touch-acrylic.png")
    if not args.public:
        export_pngs(page, "touch-acrylic-",1024,lambda: tap(284,28),tap)
        benchmark(page,"touch","acrylic")
    context.close()

def surface_session(browser, mobile):
    size = {"width": 390, "height": 844} if mobile else {"width": 1160, "height": 780}
    context = browser.new_context(viewport=size, is_mobile=mobile, has_touch=mobile,
                                  device_scale_factor=2 if mobile else 1, accept_downloads=True)
    label = "touch" if mobile else "desktop"
    page = context.new_page()
    errors = []
    page.on("pageerror", lambda error: errors.append(str(error)))
    opened(page)
    cdp = context.new_cdp_session(page) if mobile else None
    def touch(kind, *points):
        cdp.send("Input.dispatchTouchEvent", {"type": kind, "touchPoints": [
            {"x": x, "y": y, "id": 29} for x, y in points]})
        frames(page)
    def press(x, y):
        if mobile:
            touch("touchStart", (x, y))
            touch("touchEnd")
        else:
            click(page, x, y)
    def tools(opened):
        if mobile and bool(metric(page, 13)) != opened:
            press(350, 28)
            wait_metric(page, 13, "==", int(opened))
    def file_menu():
        press(284 if mobile else 1119, 28)
        wait_metric(page, 14, "==", 1)
    def draw_line(x1, y1, x2, y2):
        if mobile:
            touch("touchStart", (x1, y1))
            touch("touchMove", (x2, y2))
            touch("touchEnd")
        else:
            page.mouse.move(x1, y1)
            page.mouse.down()
            page.mouse.move(x2, y2, steps=7)
            frames(page)
            page.mouse.up()
            frames(page)
    tools(True)
    press(290 if mobile else 1085, 550)  # Ink drop study
    wait_metric(page, 13, "==", 0)
    x, y, w, h = [metric(page, i) for i in [7, 8, 9, 10]]
    point = (x + .42*w, y + .48*h)
    if mobile:
        touch("touchStart", point)
    else:
        page.mouse.move(*point)
        page.mouse.down()
    wait_metric(page, 36, ">", .025)
    if mobile:
        touch("touchEnd")
    else:
        page.mouse.up()
    tools(True)
    press(133 if mobile else 942, 550)  # Inspect surface
    wait_metric(page, 33, "==", 1)
    press(*point)
    wait_metric(page, 33, "==", 2)
    height, time, volume = [metric(page, i) for i in (34, 1, 36)]
    assert height > .1 and volume > .02
    controls = .48*size["height"] + 169
    left, right = size["width"]*.26, size["width"]*.75
    press(left, controls)
    wait_metric(page, 37, "==", 0)
    page.screenshot(path=args.output/(label+"-ink-section.png"))
    plot = {"x": 18, "y": 106, "width": size["width"]-36, "height": int(.48*size["height"])-8}
    section_image = page.screenshot(clip=plot)
    press(right, controls)
    wait_metric(page, 37, ">", 0)
    first_light = page.screenshot(clip=plot)
    assert first_light != section_image
    press(right, controls+43)  # lamp
    assert page.screenshot(clip=plot) != first_light
    press(left, controls+43)   # camera
    press(left, controls+86)   # magnification
    assert (height, time, volume) == tuple(metric(page, i) for i in (34, 1, 36))
    page.screenshot(path=args.output/(label+"-ink-bead.png"))
    press(right, 32)
    wait_metric(page, 33, "==", 0)
    tools(True)
    press(108 if mobile else 933, 93)
    wait_metric(page, 35, "==", 1)
    press(291 if mobile else 1070, 178)
    wait_metric(page, 19, "==", 3)
    press(137 if mobile else 945, 342)  # Primed canvas
    tools(False)
    start, end = (x+.26*w, y+.57*h), (x+.48*w, y+.58*h)
    draw_line(*start, *end)
    wait_metric(page, 30, ">", .01)
    tools(True)
    press(210 if mobile else 1014, 625)
    wait_metric(page, 33, "==", 1)
    press((start[0]+end[0])*.5, (start[1]+end[1])*.5)
    wait_metric(page, 33, "==", 2)
    assert metric(page, 34) > 0
    page.screenshot(path=args.output/(label+"-impasto.png"))
    press(right, 32)
    wait_metric(page, 33, "==", 0)
    if not args.public:
        file_menu()
        press(171 if mobile else 940, 134)  # Save in studio
        wait_metric(page, 14, "==", 0)
        page.wait_for_timeout(500)
        page.reload()
        page.wait_for_function("() => document.getElementById('boot').hidden")
        wait_metric(page, 30, ">", .01)
        assert metric(page, 19) == 3
        if args.transfer:
            transfer = args.transfer.resolve()
            project = args.output/(label+"-native-oil.lcw")
            subprocess.run([transfer,"write-oil",project],check=True)
            file_menu()
            with page.expect_file_chooser(timeout=8000) as info:
                press(145 if mobile else 940,314)
            info.value.set_files(project)
            wait_metric(page,1,"==",12*86400*30)
            assert metric(page, 12) and metric(page, 31)>0 and metric(page, 32)==1
            x, y, w, h = [metric(page, i) for i in [7, 8, 9, 10]]
            draw_line(x+.62*w, y+.43*h, x+.78*w, y+.50*h)
            file_menu()
            with page.expect_download() as downloaded:
                press(303 if mobile else 1075,314)
            returned = args.output/(label+"-returned-oil.lcw")
            downloaded.value.save_as(returned)
            subprocess.run([transfer,"verify-oil",returned],check=True)
        export_pngs(page,label+"-oil-",1024 if mobile else 2048,file_menu,press)
        benchmark(page,label,"oil")
    assert not errors, errors
    context.close()

with sync_playwright() as pw:
    executable=os.environ.get("CHROMIUM")
    browser=pw.chromium.launch(executable_path=executable, args=["--no-sandbox","--use-angle=swiftshader","--enable-unsafe-swiftshader"])
    try:
        desktop(browser)
        touchscreen(browser)
        surface_session(browser, False)
        surface_session(browser, True)
    except Exception:
        for index, context in enumerate(browser.contexts):
            for number, page in enumerate(context.pages):
                prefix=args.output/f"failure-{index}-{number}"
                page.screenshot(path=prefix.with_suffix(".png"),timeout=5000)
                state=page.evaluate("() => window.Module && typeof Module._lc_browser_metric === 'function' ? Array.from({length:38},(_,i)=>Module._lc_browser_metric(i)) : []")
                prefix.with_suffix(".json").write_text(json.dumps({"url":page.url,"metrics":state}))
        raise
    finally:
        browser.close()
print("Desktop writing and touch session passed at "+args.url)
