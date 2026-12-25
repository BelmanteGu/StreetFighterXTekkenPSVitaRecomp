"""eaf.py <file.eaf> [out folder] [regex]: Street Fighter X Tekken's archives ("#EAF": count at 16, entries of 0x120 bytes from
0x80: name[256], u64 offset, u64 size). Without a folder: the list."""
import sys, os, re, struct
def entries(p):
    f = open(p, 'rb'); h = f.read(0x80); assert h[:4] == b'#EAF'; n = struct.unpack_from('<I', h, 16)[0]; t = f.read(n * 0x120)
    for i in range(n): b = t[i * 0x120:(i + 1) * 0x120]; yield (b[:256].split(b'\0')[0].decode('latin1').replace('\\', '/'), *struct.unpack_from('<2Q', b, 256))
if __name__ == '__main__':
    p = sys.argv[1]; f = open(p, 'rb'); out = sys.argv[2] if len(sys.argv) > 2 else None; rx = re.compile(sys.argv[3] if len(sys.argv) > 3 else '')
    for name, o, n in entries(p):
        if not rx.search(name): continue
        if not out: print(n, name); continue
        q = os.path.normpath(os.path.join(out, name)); assert q.startswith(os.path.normpath(out) + os.sep); os.makedirs(os.path.dirname(q), exist_ok=True)
        f.seek(o); open(q, 'wb').write(f.read(n))
