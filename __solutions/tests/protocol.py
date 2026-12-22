"""ComfyUI contract fixture. No model or external connection."""
import json, shutil, subprocess, sys, threading, struct, zlib
from http.server import BaseHTTPRequestHandler, HTTPServer

def chunk(tag, data):
    return struct.pack(">I", len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data))
test_png = (b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",1,1,8,6,0,0,0))
            +chunk(b"IDAT",zlib.compress(b"\0\x88\x20\x10\xff"))+chunk(b"IEND",b""))
calls=[]
class Server(BaseHTTPRequestHandler):
    def send(self,data):
        if not isinstance(data,bytes):
            data=json.dumps(data).encode()
        self.send_response(200)
        self.send_header("Content-Length",str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path.startswith('/view?'):
            self.send(test_png)
        elif self.path.startswith('/history/'):
            self.send({"job":{"outputs":{"9":{"images":[{"filename":"pose.png","type":"temp"}]}}}})
        elif self.path.startswith('/object_info/'):
            self.send({"CheckpointLoaderSimple":{"input":{"required":{"ckpt_name":[["fixture.safetensors"]]}}}})
        else:
            self.send_error(404)

    def do_POST(self):
        data=self.rfile.read(int(self.headers["Content-Length"]))
        if self.path=='/upload/image':
            assert b"image/png" in data and b"PNG" in data
            self.send({"name":"test.png"})
        elif self.path=='/prompt':
            nodes=json.loads(data)["prompt"]
            assert nodes["1"]["inputs"]["ckpt_name"]=="fixture.safetensors"
            assert nodes["7"]["inputs"]["latent_image"][0] in nodes
            assert nodes["9"]["class_type"]=="PreviewImage"
            calls.append(nodes["2"]["inputs"]["text"])
            self.send({"prompt_id":"job"})
        else:
            self.send_error(404)

with HTTPServer(("127.0.0.1",0),Server) as server:
    threading.Thread(target=server.serve_forever,daemon=True).start()
    command=[sys.argv[1],str(server.server_port)]
    if shutil.which("ffmpeg"):
        subprocess.run(["ffmpeg","-loglevel","error","-y","-f","lavfi","-i","color=c=cyan:s=32x32:r=12:d=1","study.mp4"],check=True)
        command.append("video")
    subprocess.run(command,check=True)
    assert any("South west" in call for call in calls)
    server.shutdown()
