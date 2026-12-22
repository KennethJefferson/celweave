"""Exercise the production console executable over both command line and stdio."""
import json
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()


def run(*args, success=True):
    proc = subprocess.run([exe, *map(str, args)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=10)
    assert (proc.returncode == 0) == success, (args, proc.returncode, proc.stderr)
    if success:
        return json.loads(proc.stdout)
    assert proc.returncode == 1 and proc.stderr, (args, proc.returncode)


def dimensions(path):
    buf = path.read_bytes()
    assert buf.startswith(b"\x89PNG\r\n\x1a\n")
    return struct.unpack(">II", buf[16:24])


with tempfile.TemporaryDirectory(dir=Path.cwd()) as temp:
    root = Path(temp)
    source = root / "Kite spring Ω.celw"
    run("example", source)
    info = run("inspect", source)
    assert info["name"] == "Kite" and len(info["layers"]) == 5
    before = source.read_bytes()
    run("example", source, success=False)
    run("new", root / "bad.celw", 12, 16, -4, success=False)
    run("new", root / "bad.celw", "12px", 16, 4, success=False)
    run("new", root / "empty.celw", 12, 16, 4)
    assert run("inspect", root / "empty.celw")["width"] == 12
    art = root / "edited.celw"
    plugin = root / "effects.cwplugin"
    steps = [
        {"op":"fps", "value":23}, {"op":"preset", "name":"Dawn \u2600"},
        {"op":"scene", "x":26, "light":58, "particles":24, "bloom":45},
        {"op":"effects", "layer":1, "glow":1, "parallax":166},
        {"op":"key", "layer":2, "direction":1, "frame":5, "angle":18, "ease":65},
        {"op":"event", "frame":3, "direction":2, "name":"step"},
        {"op":"layer", "name":"Hat"}, {"op":"pixel", "layer":5, "x":5, "y":5, "rgb":255},
        {"op":"motion", "name":"Spin", "frames":3}]
    plugin.write_text(json.dumps({"steps": steps}), encoding="utf-8-sig")
    run("apply", source, art, plugin)
    info = run("inspect", art)
    assert len(info["layers"]) == 6 and info["motions"][0]["fps"] == 23
    assert info["motions"][-1]["frames"] == 3 and info["outfits"][-1] == "Dawn \u2600"
    for bad in [[{"op":"layer", "name":"first"}, {"op":"unknown"}],
                [{"op":"lock", "value":True}, {"op":"move"}],
                [{"op":"scene","light":180}], [{"op":"pixel", "direction":-1}]]:
        plugin.write_text(json.dumps({"steps":bad}), encoding="utf-8")
        run("apply", source, root / "invalid.celw", plugin, success=False)
        assert not (root / "invalid.celw").exists()
    assert before == source.read_bytes()
    for fmt, size in [("frame",(128,128)), ("strip",(1024,128)), ("sheet",(1024,1024)), ("animation",(128,128))]:
        output = root / (fmt + (".apng" if fmt == "animation" else ".png"))
        run("export", art, output, fmt, 0, 2, 3)
        assert dimensions(output) == size
    run("export", art, root / "original.png", "frame", 0,2,3)
    run("export", source, root / "plain.png", "frame", 0,2,3)
    assert (root / "original.png").read_bytes() == (root / "frame.png").read_bytes()
    assert (root / "plain.png").read_bytes() != (root / "frame.png").read_bytes()
    run("export", art, root / "pack", "atlas")
    atlas = json.loads((root / "pack" / "atlas.json").read_bytes())
    assert len(atlas["frames"]) == 64 and atlas["frames"][19]["event"] == "step"
    run("export", art, root / "bad.png", "frame", 0, 8, 0, success=False)
    for fmt in ("godot","unity","gamemaker","rpg","batch"):
        run("export", root / "empty.celw", root / fmt, fmt)
        assert list((root / fmt).rglob("*.png"))

    with subprocess.Popen([exe,"mcp"], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as rpc:
        def invoke(method, params=None, rid="res"):
            req = {"jsonrpc":"2.0","method":method,"params":params or {}}
            if rid is not None:
                req["id"] = rid
            rpc.stdin.write((json.dumps(req) + "\n").encode())
            rpc.stdin.flush()
            if rid is not None:
                response = json.loads(rpc.stdout.readline())
                assert response["id"] == rid and response["jsonrpc"]=="2.0", response
                return response

        def tool(name, **args):
            return invoke("tools/call", {"name":"celweave_"+name,"arguments":args})["result"]

        result = invoke("initialize", {"protocolVersion":"2025-06-18","clientInfo":{"name":"test","version":"1"},"capabilities":{}}, 0)
        assert result["result"]["capabilities"] == {"tools":{}}
        invoke("notifications/initialized",rid=None)
        assert invoke("ping")["result"] == {}
        assert len(invoke("tools/list")["result"]["tools"]) == 4
        new = str(root / "stdio.celw")
        dest = str(root / "studio.celw")
        assert "isError" not in tool("example", output=new)
        assert tool("example", output=new)["isError"] is True
        assert "isError" not in tool("apply", input=new, output=dest, steps=steps)
        assert json.loads(tool("inspect",input=dest)["content"][0]["text"]) == info
        assert "isError" not in tool("export",input=dest,output=str(root / "rpc.png"),format="frame",direction=2,frame=3)
        assert (root / "rpc.png").read_bytes() == (root / "frame.png").read_bytes()
        rpc.stdin.write(b"invalid-json\n")
        rpc.stdin.flush()
        assert json.loads(rpc.stdout.readline())["error"]["code"] == -32700
        assert invoke("no_such_method")["error"]["code"] == -32601
        rpc.stdin.close()
        assert rpc.wait(5) == 0
print("PASS CLI exports, Unicode, recipes, input preservation and MCP stdio")
