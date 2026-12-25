"""emz.py <file.emz> [out prefix]: Street Fighter X Tekken's containers ("#EMZ": deflated "#EMB": count at 12, table at 32 of
u32 offset (from its own place), u32 size): GFX movies, DDS and GXT pictures. images(path) gives the pictures."""
import sys, os, io, struct, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image
import gxt
def unpack(p):
    d = open(p, 'rb').read()
    if d[:4] == b'#EMZ': d = zlib.decompressobj(-15).decompress(d[struct.unpack_from('<I', d, 12)[0]:])
    if d[:4] != b'#EMB': return [d]
    out = []
    for i in range(struct.unpack_from('<I', d, 12)[0]): o = 32 + 8 * i; a, n = struct.unpack_from('<2I', d, o); out.append(d[o + a:o + a + n])
    return out
def image(b): return gxt.decode(b) if b[:3] == b'GXT' else Image.open(io.BytesIO(b)).convert('RGBA') if b[:4] == b'DDS ' else None
def images(p): return [(i, m) for i, m in ((i, image(b)) for i, b in enumerate(unpack(p))) if m]
if __name__ == '__main__':
    for i, b in enumerate(unpack(sys.argv[1])):
        m = image(b); print(i, b[:3], len(b), m and m.size)
        if len(sys.argv) > 2: m.save(f'{sys.argv[2]}_{i}.png') if m else open(f'{sys.argv[2]}_{i}.bin', 'wb').write(b)
