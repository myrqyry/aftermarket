#!/usr/bin/env python3
"""Opt-in Linux OBS layout qualification via a local Qt Commander checkout.

Run with its venv Python; starts only disposable OBS instances on Xvfb.
Requires system python3 with python-xlib, OBS and xvfb-run.
"""
import argparse
import asyncio
import base64
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

THEMES = {
    "dark": "com.myrqyry.Colorway.Neumorphic.DarkHorizon",
    "light": "com.myrqyry.Colorway.Neumorphic.RosePineDawn.Love",
}
# Only the child of our own Xvfb invocation and the exact OBS PID are targeted.
RESIZE = """
from Xlib import display, X
import sys
d = display.Display()
pid, width, height = map(int, sys.argv[1:4])
title_prefix = sys.argv[4] if len(sys.argv) > 4 else 'OBS '
atom = d.intern_atom('_NET_WM_PID')
matches = []
for w in d.screen().root.query_tree().children:
    prop = w.get_full_property(atom, X.AnyPropertyType)
    name = w.get_wm_name()
    if prop is not None and len(prop.value) and prop.value[0] == pid and isinstance(name, str) and name.strip().startswith(title_prefix):
        matches.append(w)
assert len(matches) == 1, f'Expected exactly one OBS X11 window, got {len(matches)}'
matches[0].configure(width=width, height=height)
d.sync()
"""

# Qt Commander cannot address QGraphicsItems directly or choose a drag start
# inside a QWidget. Locate the six rendered video sockets in the fixture,
# then use real XTEST pointer events only on the private Xvfb display.
GRAPH_DRAG = """
from PIL import Image
from Xlib import display, X
from Xlib.ext import xtest
from itertools import groupby
import sys, time
path, tag, mode = sys.argv[1:4]
ox, oy, width, height = map(int, sys.argv[4:])
im = Image.open(path).convert('RGB')
assert im.size == (width,height), (im.size,width,height)
color = (108,196,224) if tag == 'dark' else (32,123,151)
columns = {}
for x in range(im.width):
    ys = [y for y in range(min(im.height,150)) if im.getpixel((x,y)) == color]
    if len(ys) >= 6:
        columns[x] = ys
sockets = []
for _, group in groupby(enumerate(columns),lambda z:z[1]-z[0]):
    xs = [x for _,x in group]
    ys = [y for x in xs for y in columns[x]]
    assert 5 <= len(xs) <= 14, xs
    sockets.append(((xs[0]+xs[-1])//2,(min(ys)+max(ys))//2))
assert len(sockets)==6, sockets
if mode == 'wire':
    start,end = sockets[4],sockets[1]
elif mode == 'invalid':
    start,end = sockets[4],sockets[2]
elif mode == 'self':
    start,end = sockets[4],sockets[3]
elif mode == 'free':
    start = ((sockets[3][0]+sockets[4][0])//2,sockets[3][1]-52)
    end = (start[0],start[1]+100)
else:
    # The second filter grip is centered between its input/output; its
    # three-dot handle lies above the video I/O row.
    start = ((sockets[3][0]+sockets[4][0])//2,sockets[3][1]-52)
    end = (sockets[1][0]+25,start[1])
assert all(0<=x<width and 0<=y<height for x,y in (start,end))
d=display.Display()
screen=d.screen()
assert all(0<=ox+x<screen.width_in_pixels and 0<=oy+y<screen.height_in_pixels
           for x,y in (start,end))
xtest.fake_input(d,X.MotionNotify,x=ox+start[0],y=oy+start[1]);d.sync()
xtest.fake_input(d,X.ButtonPress,1);d.sync()
try:
    for i in range(1,11):
        x=ox+start[0]+(end[0]-start[0])*i//10
        y=oy+start[1]+(end[1]-start[1])*i//10
        xtest.fake_input(d,X.MotionNotify,x=x,y=y);d.sync();time.sleep(.025)
finally:
    xtest.fake_input(d,X.ButtonRelease,1);d.sync();d.close()
print(mode, 'sockets', sockets, 'drag', start, end, flush=True)
"""


def decode(result):
    return next(json.loads(c.text) for c in result.content if getattr(c, "text", None))


def overlap(a, b):
    return (a["x"] < b["x"] + b["w"] and b["x"] < a["x"] + a["w"]
            and a["y"] < b["y"] + b["h"] and b["y"] < a["y"] + a["h"])


def within(a, b):
    return (a["x"] >= 0 and a["y"] >= 0 and
            a["x"] + a["w"] <= b["w"] and a["y"] + a["h"] <= b["h"])


async def inspect(args, work, tag, theme):
    home = work / tag / "home"
    cfg = home / ".config/obs-studio"
    (cfg / "plugins").mkdir(parents=True)
    shutil.copytree(args.plugin, cfg / "plugins/aftermarket", symlinks=False)
    shutil.copytree(args.themes, cfg / "themes", symlinks=False)
    (cfg / "plugin_config/aftermarket").mkdir(parents=True)
    (cfg / "plugin_config/aftermarket/rules.json").write_text(
        '{"enabled":true,"motion":false,"rules":[]}')
    (cfg / "user.ini").write_text(
        f"[General]\nFirstRun=true\nConfirmOnExit=false\n[Appearance]\nTheme={theme}\nFontScale=10\nDensity=-2\n")
    scenes = cfg / "basic/scenes"
    scenes.mkdir(parents=True)
    shutil.copyfile(args.fixture, scenes / "Untitled.json")
    rv = work / tag / "rendezvous"
    rv.mkdir(mode=0o700)
    env = dict(os.environ, HOME=str(home), XDG_CONFIG_HOME=str(home/".config"),
               XDG_CACHE_HOME=str(home/".cache"), XDG_DATA_HOME=str(home/".local/share"),
               QT_COMMANDER_RENDEZVOUS=str(rv), LD_PRELOAD=str(args.runtime),
               LIBGL_ALWAYS_SOFTWARE="1", LP_NUM_THREADS="2")
    with (work / tag / "obs.log").open("w") as log:
        p = subprocess.Popen(["/usr/bin/obs", "--multi", "--disable-shutdown-check",
                              "--disable-missing-files-check", "--no-updater"],
                             env=env, stdout=log, stderr=subprocess.STDOUT)
        try:
            desc = rv / f"descriptor-{p.pid}.json"
            for _ in range(100):
                if desc.exists():
                    break
                if p.poll() is not None:
                    raise RuntimeError(f"OBS exited {p.returncode}")
                await asyncio.sleep(.2)
            assert desc.exists(), "missing descriptor"
            params = StdioServerParameters(command=sys.executable,
                args=["-m", "qt_commander.server"], cwd=str(args.runtime_root))
            async with stdio_client(params) as (reader, writer):
                async with ClientSession(reader, writer) as m:
                    await m.initialize()
                    attached = decode(await m.call_tool("qt_attach", {"descriptor": str(desc)}))
                    assert attached.get("ok"), attached
                    sid = attached["session_id"]

                    async def call(tool, **kw):
                        result = decode(await m.call_tool(tool, {"session_id": sid, **kw}))
                        assert result.get("ok", True) and not result.get("error"), result
                        return result

                    async def get(name, **kw):
                        return await call("qt_get", target={"object_name": name}, **kw)

                    for _ in range(60):
                        raw = decode(await m.call_tool("qt_get", {
                            "session_id": sid, "target": {"object_name": "aftermarket-command-center"},
                            "props": ["visible"]}))
                        if raw.get("props", {}).get("visible"):
                            break
                        await asyncio.sleep(.25)
                    assert raw.get("props", {}).get("visible"), raw
                    dock = await get("aftermarket-source-inspector-dock", include_hidden=True,
                                     props=["windowTitle"])
                    assert dock["props"]["windowTitle"] == "Source Inspector"
                    results = []
                    for requested in (1450, 1100, 850, 640, 1450):
                        subprocess.run(["/usr/bin/python3", "-c", RESIZE, str(p.pid),
                                        str(requested), "820"], check=True, timeout=5)
                        await asyncio.sleep(.35)
                        windows = await call("qt_windows")
                        main = next(x for x in windows["windows"] if x["class"] == "OBSBasic")
                        bar = await call("qt_get", target={"class": "QMenuBar"})
                        field = await get("aftermarket-command-center", include_hidden=True,
                                          props=["visible", "enabled"])
                        actions = await call("qt_items", owner=bar["id"], limit=100)
                        assert actions["items"], "menu actions missing"
                        visible = field["props"]["visible"]
                        width = main["rect"]["w"]
                        if visible:
                            assert within(field["rect"], bar["rect"]), (field, bar)
                            assert all(not overlap(field["rect"], x["rect"])
                                       for x in actions["items"]), (field, actions)
                            assert field["rect"]["w"] >= 180, field
                        print(tag, "requested", requested, "actual", width,
                              "visible", visible, "launcher", field["rect"], flush=True)
                        results.append({"requested": requested, "actual": width,
                                        "visible": visible, "launcher": field["rect"],
                                        "menu": bar["rect"], "menu_items": actions["items"]})
                    assert results[0]["visible"] and results[-1]["visible"], "wide launcher lost"
                    assert len({x["actual"] for x in results}) >= 3, "resize did not exercise layout"
                    assert results[-1]["actual"] == results[0]["actual"], "restore size mismatch"
                    assert any(not x["visible"] for x in results), "no narrow hide branch exercised"
                    await call("qt_act", target={"object_name": "aftermarket-command-center"},
                               action="click", settle_ms=200)
                    popup = await get("aftermarket-command-popup", props=["visible"])
                    assert popup["props"]["visible"], popup
                    await call("qt_act", target={"object_name": "aftermarket-command-input"},
                               action="type", text="/workspace", clear=True, settle_ms=200)
                    items = await call("qt_items", owner={"object_name": "aftermarket-command-results"})
                    assert any("Open Workspace" in i["props"]["text"] for i in items["items"]), items
                    shot = await m.call_tool("qt_screenshot", {"session_id": sid,
                        "target": popup["id"], "max_width": 900})
                    image = next(c for c in shot.content if getattr(c, "type", None) == "image")
                    (work / tag / "popup.png").write_bytes(base64.b64decode(image.data))
                    await call("qt_act", target={"object_name": "aftermarket-command-input"},
                               action="key", keys=["Escape"], settle_ms=200)
                    assert not (await get("aftermarket-command-popup", include_hidden=True,
                                          props=["visible"]))["props"]["visible"]
                    # Execute only a harmless fixture-source inspection command.
                    await call("qt_act", target={"object_name": "aftermarket-command-center"},
                               action="click", settle_ms=200)
                    await call("qt_act", target={"object_name": "aftermarket-command-input"},
                               action="type", text="@Native graph fixture", clear=True, settle_ms=250)
                    matches = await call("qt_items", owner={"object_name": "aftermarket-command-results"})
                    source_matches = [i for i in matches["items"] if i["props"]["text"].startswith("Native graph fixture  ·  Source  ·")]
                    assert len(source_matches) == 1 and source_matches[0]["props"]["selected"], matches
                    await call("qt_act", target={"object_name": "aftermarket-command-input"},
                               action="key", keys=["Return"], settle_ms=400)
                    heading = await get("aftermarket-inspect-name", props=["text"])
                    assert heading["props"]["text"] == "Native graph fixture", heading
                    await call("qt_act", target={"object_name": "aftermarket-inspect-filter-graph-toggle"},
                               action="click", settle_ms=300)
                    graph = await get("aftermarket-filter-graph", props=["visible"])
                    assert graph["props"]["visible"] and graph["rect"]["w"] > 0, graph
                    names = ["aftermarket-filter-graph-fit-node", "aftermarket-filter-graph-fit-all",
                             "aftermarket-filter-graph-focus", "aftermarket-filter-graph-direction",
                             "aftermarket-filter-graph-free", "aftermarket-filter-graph-reset",
                             "aftermarket-filter-graph-tidy"]
                    controls = [await get(name, props=["visible", "enabled", "text"]) for name in names]
                    assert all(x["props"]["visible"] for x in controls), controls
                    assert all(not overlap(a["rect"], b["rect"])
                               for i, a in enumerate(controls) for b in controls[i+1:]), controls
                    direction = await get("aftermarket-filter-graph-direction", props=["checked"])
                    await call("qt_act", target=direction["id"], action="click", settle_ms=250)
                    changed = await get("aftermarket-filter-graph-direction", props=["checked"])
                    assert changed["props"]["checked"] != direction["props"]["checked"], changed
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-fit-all"},
                               action="click", settle_ms=200)
                    # Resize the actual floating inspector, rather than assuming
                    # resizing the main window also changes the dock's width.
                    dock = await get("aftermarket-source-inspector-dock", props=["floating"])
                    await call("qt_set", target=dock["id"], name="floating", value=True)
                    await asyncio.sleep(.3)
                    floating = await get("aftermarket-source-inspector-dock", props=["floating", "visible"])
                    assert floating["props"]["floating"] and floating["props"]["visible"], floating
                    narrow = []
                    for requested in (540, 400, 300, 220, 540):
                        subprocess.run(["/usr/bin/python3", "-c", RESIZE, str(p.pid),
                                        str(requested), "650", "Source Inspector"], check=True, timeout=5)
                        await asyncio.sleep(.35)
                        graph = await get("aftermarket-filter-graph", props=["visible"])
                        inspector = await get("aftermarket-source-inspector", props=["visible"])
                        dock = await get("aftermarket-source-inspector-dock", props=["floating"])
                        controls_now = [await get(name, props=["visible", "enabled", "text"])
                                        for name in names]
                        assert all(x["props"]["visible"] for x in controls_now), controls_now
                        assert all(not overlap(a["rect"], b["rect"])
                                   for i, a in enumerate(controls_now) for b in controls_now[i+1:]), controls_now
                        assert graph["rect"]["w"] > 0 and graph["rect"]["h"] > 0, graph
                        # These seven controls share the toolbar parent; its
                        # width cannot exceed the containing inspector.
                        assert all(within(x["rect"], inspector["rect"]) for x in controls_now), controls_now
                        await call("qt_act", target={"object_name": "aftermarket-filter-graph-fit-all"},
                                   action="click", settle_ms=100)
                        narrow.append({"requested": requested, "dock": dock["rect"],
                                       "inspector": inspector["rect"], "graph": graph["rect"],
                                       "controls": controls_now})
                        print(tag, "graph width request", requested, "dock", dock["rect"]["w"],
                              "canvas", graph["rect"]["w"], flush=True)
                    assert len({x["graph"]["w"] for x in narrow}) >= 3, narrow
                    assert narrow[0]["graph"]["w"] == narrow[-1]["graph"]["w"], narrow
                    (work / tag / "graph-resize.json").write_text(json.dumps(narrow, indent=2))
                    subprocess.run(["/usr/bin/python3", "-c", RESIZE, str(p.pid),
                                    "1400", "850", "Source Inspector"], check=True, timeout=5)
                    await asyncio.sleep(.35)
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-fit-all"},
                               action="click", settle_ms=250)
                    async def filter_order():
                        await call("qt_act", target={"object_name": "aftermarket-inspect-filter-graph-toggle"},
                                   action="click", settle_ms=250)
                        items = await call("qt_items", owner={"object_name": "aftermarket-inspect-filter-list"})
                        order = [i["props"]["text"] for i in items["items"]]
                        await call("qt_act", target={"object_name": "aftermarket-inspect-filter-graph-toggle"},
                                   action="click", settle_ms=250)
                        await call("qt_act", target={"object_name": "aftermarket-filter-graph-fit-all"},
                                   action="click", settle_ms=250)
                        return order

                    async def drag(mode):
                        graph = await get("aftermarket-filter-graph")
                        tree = await call("qt_query", scope={"id": graph["id"]}, max_depth=1,
                                          coords="screen", props=["visible"])
                        node = next(x for x in tree["tree"] if x["id"] == graph["id"])
                        rect = node["screen_rect"]
                        shot = await m.call_tool("qt_screenshot", {"session_id": sid,
                            "target": graph["id"], "max_width": 1600})
                        image = next(c for c in shot.content if getattr(c, "type", None) == "image")
                        path = work / tag / f"graph-before-{mode}.png"
                        path.write_bytes(base64.b64decode(image.data))
                        subprocess.run(["/usr/bin/python3", "-c", GRAPH_DRAG, str(path), tag, mode,
                                        *[str(rect[k]) for k in ("x","y","w","h")]],
                                       check=True, timeout=10)
                        await asyncio.sleep(.6)

                    initial_order = await filter_order()
                    assert len(initial_order) == 2 and set(initial_order) == {"Native warm", "Native cool"}, initial_order
                    await drag("wire")
                    wire_order = await filter_order()
                    print(tag, "wire filter order", initial_order, "->", wire_order, flush=True)
                    assert wire_order == initial_order[::-1], (initial_order, wire_order)
                    await drag("grip")
                    grip_order = await filter_order()
                    print(tag, "grip filter order", wire_order, "->", grip_order, flush=True)
                    assert grip_order == initial_order, (initial_order, grip_order)
                    # Undo/redo through the actual OBS Edit menu, not the graph.
                    async def history(kind):
                        bar = await call("qt_get", target={"class": "QMenuBar"})
                        items = await call("qt_items", owner=bar["id"])
                        edit = next(i for i in items["items"] if i["props"]["text"].replace("&","") == "Edit")
                        await call("qt_act", target=edit["id"], action="click", settle_ms=150)
                        menu = await call("qt_get", target={"class": "QMenu"})
                        actions = await call("qt_items", owner=menu["id"])
                        target = next(i for i in actions["items"] if i["props"]["text"].replace("&","").startswith(kind))
                        assert target["props"]["enabled"] and "Reorder filter graph" in target["props"]["text"], target
                        print(tag, kind, target["props"], flush=True)
                        await call("qt_act", target=target["id"], action="click", settle_ms=350)
                        await asyncio.sleep(1.0)  # Inspector polls native state every 750 ms.
                        return await filter_order()

                    undo_order = await history("Undo")
                    assert undo_order == wire_order, undo_order
                    redo_order = await history("Redo")
                    assert redo_order == initial_order, redo_order
                    for mode in ("invalid", "self"):
                        await drag(mode)
                        assert await filter_order() == initial_order, mode
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-free"},
                               action="click", settle_ms=200)
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-fit-all"},
                               action="click", settle_ms=250)
                    await drag("free")
                    feedback = await get("aftermarket-inspect-feedback", props=["text"])
                    print(tag, "free placement feedback", feedback["props"], flush=True)
                    assert "Node position saved" in feedback["props"]["text"], feedback
                    assert await filter_order() == initial_order
                    layout_path = cfg / "plugin_config/aftermarket/filter-graph-layouts.json"
                    owner = "da48a101-b4ae-4efb-82f6-2018c56909e1"
                    def positions():
                        saved = json.loads(layout_path.read_text())
                        return json.loads(saved["types"]["filter-graph:v1:horizontal"][owner])["positions"]
                    placed = positions()
                    assert len(placed) == 1 and next(iter(placed.values()))[1] > 80, placed
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-reset"},
                               action="click", settle_ms=250)
                    assert not positions(), positions()
                    await call("qt_act", target={"object_name": "aftermarket-filter-graph-free"},
                               action="click", settle_ms=200)
                    assert await filter_order() == initial_order
                    (work / tag / "graph-order.json").write_text(json.dumps({
                        "initial": initial_order, "wire": wire_order, "grip": grip_order,
                        "undo": undo_order, "redo": redo_order,
                        "invalid_and_self_unchanged": True, "free_positions": placed,
                        "reset": positions()}, indent=2))
                    print(tag, "PASS: undo/redo, invalid wires, persisted free position and reset", flush=True)
                    print(tag, "PASS: real wire and grip drag changed native list order", flush=True)
                    await call("qt_set", target=dock["id"], name="floating", value=False)
                    await asyncio.sleep(.3)
                    assert not (await get("aftermarket-source-inspector-dock", props=["floating"]))["props"]["floating"]
                    print(tag, "PASS: graph floating resize, fit-all and redock", flush=True)
                    graph = await get("aftermarket-filter-graph", props=["visible"])
                    shot = await m.call_tool("qt_screenshot", {"session_id": sid,
                        "target": graph["id"], "max_width": 900})
                    image = next(c for c in shot.content if getattr(c, "type", None) == "image")
                    (work / tag / "graph.png").write_bytes(base64.b64decode(image.data))
                    await call("qt_act", target={"object_name": "aftermarket-inspect-filter-graph-toggle"},
                               action="click", settle_ms=250)
                    filters = await call("qt_items", owner={"object_name": "aftermarket-inspect-filter-list"})
                    assert any("Native warm" in i["props"]["text"] for i in filters["items"]), filters
                    print(tag, "PASS: fixture source inspection, graph toolbar, direction, fit, list restored", flush=True)
                    # Query native dock header buttons in dock-local coordinates.
                    sources = await get("sourcesDock")
                    header = await call("qt_query", scope={"id": sources["id"]},
                                        max_depth=1, props=["visible", "toolTip"])
                    dock_root = next(x for x in header["tree"] if x["id"] == sources["id"])
                    children = dock_root["children"]
                    print(tag, "source dock children", [(x["objectName"], x["class"], x["rect"]) for x in children], flush=True)
                    more = next(x for x in children if x["objectName"] == "aftermarket-dock-more")
                    icon = next(x for x in children if x["objectName"] == "aftermarket-dock-title-icon")
                    assert more["props"]["visible"] and more["props"]["toolTip"] == "Dock options", more
                    assert within(more["rect"], sources["rect"]), more
                    assert within(icon["rect"], sources["rect"]) and not overlap(icon["rect"], more["rect"]), icon
                    assert more["rect"]["y"] + more["rect"]["h"] <= 48, more
                    (work / tag / "dock-header.json").write_text(json.dumps(header, indent=2))
                    print(tag, "PASS: Sources dock header containment and non-overlap", flush=True)
                    (work / tag / "graph-controls.json").write_text(json.dumps(controls, indent=2))
                    await call("qt_detach")
                    (work / tag / "geometry.json").write_text(json.dumps(results, indent=2))
                    print(tag, "PASS: resize/menu geometry, launcher restored, popup and search", flush=True)
        finally:
            if p.poll() is None:
                p.terminate()
                try:
                    p.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    p.kill()
                    p.wait()


async def run(args, work):
    for tag, theme in THEMES.items():
        await inspect(args, work, tag, theme)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--runtime-root", type=Path, default=Path.home()/"src/qt-commander")
    p.add_argument("--plugin", type=Path, default=Path.home()/".config/obs-studio/plugins/aftermarket")
    p.add_argument("--themes", type=Path, default=Path.home()/".config/obs-studio/themes")
    p.add_argument("--fixture", type=Path, default=Path(__file__).with_name("qt-commander-scene.json"))
    p.add_argument("--worker", type=Path, help=argparse.SUPPRESS)
    args = p.parse_args()
    args.runtime_root = args.runtime_root.resolve()
    args.runtime = args.runtime_root/"build/linked/qt-commander/libqt_commander_inject.so"
    args.plugin = args.plugin.resolve()
    args.themes = args.themes.resolve()
    args.fixture = args.fixture.resolve()
    assert args.runtime.is_file() and (args.plugin/"bin/64bit/aftermarket.so").is_file()
    if args.worker:
        assert os.environ.get("QTC_LAYOUT_ISOLATED") == str(args.worker), "use parent runner"
        asyncio.run(run(args, args.worker))
        return
    work = Path(tempfile.mkdtemp(prefix="qtc-layout-"))
    print("Evidence:", work, flush=True)
    env = dict(os.environ, QTC_LAYOUT_ISOLATED=str(work))
    subprocess.run(["xvfb-run", "-a", "-s", "-screen 0 1600x1000x24",
                    sys.executable, str(Path(__file__).resolve()),
                    "--runtime-root", str(args.runtime_root), "--plugin", str(args.plugin),
                    "--themes", str(args.themes), "--fixture", str(args.fixture), "--worker", str(work)],
                   env=env, check=True, timeout=120)


if __name__ == "__main__":
    main()
