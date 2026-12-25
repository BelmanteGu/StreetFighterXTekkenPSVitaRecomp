"""gfx_ttf.py <fonts.gfx> <out folder>: the fonts of a Scaleform movie (DefineFont3's quadratic outlines) as TrueType ones, curve by
curve. Made from the player's copy: theirs, never shared."""
import sys, struct, zlib
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
class Bits:
    def __init__(s, b): s.v = int.from_bytes(b, 'big'); s.n = len(b) * 8; s.p = 0
    def u(s, k): s.p += k; return (s.v >> (s.n - s.p)) & ((1 << k) - 1)
    def i(s, k): x = s.u(k); return x - (1 << k) if k and x >> (k - 1) else x
def shape(b):   # -> contours of (point, off-curve?) from a SHAPE with one fill
    r = Bits(b); fb, lb = r.u(4), r.u(4); x = y = 0; segs = []; f0 = f1 = 0
    while True:
        if not r.u(1):
            fl = r.u(5)
            if not fl: break
            if fl & 1: k = r.u(5); x, y = r.i(k), r.i(k)
            if fl & 2: f0 = r.u(fb)
            if fl & 4: f1 = r.u(fb)
            if fl & 8: r.u(lb)
            continue
        a = (x, y); c = None
        if r.u(1):
            k = r.u(4) + 2
            if r.u(1): x += r.i(k); y += r.i(k)
            elif r.u(1): y += r.i(k)
            else: x += r.i(k)
        else: k = r.u(4) + 2; x += r.i(k); y += r.i(k); c = (x, y); x += r.i(k); y += r.i(k)
        if f0 == f1: continue
        segs.append(((x, y), c, a) if f0 else (a, c, (x, y)))   # (the fill always on the same side)
    out = []; at = {}
    for s in segs: at.setdefault(s[0], []).append(s)
    while at:
        k = next(iter(at)); s = at[k].pop(); at[k] or at.pop(k); P = [s]
        while P[-1][2] != P[0][0] and P[-1][2] in at: k = P[-1][2]; P.append(at[k].pop()); at[k] or at.pop(k)
        out.append(P)
    return out
def main(src, out):
    d = open(src, 'rb').read(); u = d[:8] + zlib.decompress(d[8:]) if d[:1] == b'C' else d; p = 8 + (5 + 4 * (u[8] >> 3) + 7) // 8 + 4
    while p < len(u):
        h = struct.unpack_from('<H', u, p)[0]; p += 2; c, n = h >> 6, h & 63
        if n == 63: n = struct.unpack_from('<I', u, p)[0]; p += 4
        b = u[p:p + n]; p += n
        if c != 75: continue
        fl = b[2]; L = b[4]; name = b[5:5 + L].rstrip(b'\0').decode(); q = 5 + L; N = struct.unpack_from('<H', b, q)[0]; q += 2; w = 4 if fl & 8 else 2
        off = struct.unpack_from(f'<{N + 1}{"I" if w == 4 else "H"}', b, q); G = [shape(b[q + off[i]:q + off[i + 1]]) for i in range(N)]
        t = q + off[N]; codes = struct.unpack_from(f'<{N}H', b, t); t += 2 * N
        A, D, _ = struct.unpack_from('<3h', b, t); adv = struct.unpack_from(f'<{N}h', b, t + 6); K = 1000 / 20480; r = lambda q: (round(q[0] * K), round(-q[1] * K))
        gl = ['.notdef']; cm = {}; g = {'.notdef': TTGlyphPen(None).glyph()}; m = {'.notdef': (500, 0)}
        for i, ch in enumerate(codes):
            pen = TTGlyphPen(None)
            for P in G[i]:
                pen.moveTo(r(P[0][0]))
                for a, c1, e in P: pen.qCurveTo(r(c1), r(e)) if c1 else pen.lineTo(r(e))
                pen.closePath()
            k = 'uni%04X' % ch
            if k in g: continue
            gl.append(k); cm[ch] = k; g[k] = pen.glyph(); m[k] = (max(0, round(adv[i] * K)), 0)
        fb = FontBuilder(1000, isTTF=True); fb.setupGlyphOrder(gl); fb.setupCharacterMap(cm); fb.setupGlyf(g)
        for k in gl: m[k] = (m[k][0], getattr(fb.font['glyf'][k], 'xMin', 0) or 0)
        a, e = round(A * K), round(abs(D) * K); fb.setupHorizontalMetrics(m); fb.setupHorizontalHeader(ascent=a, descent=-e)
        fb.setupNameTable({'familyName': name, 'styleName': 'Regular'}); fb.setupOS2(sTypoAscender=a, sTypoDescender=-e, usWinAscent=a, usWinDescent=e); fb.setupPost()
        o = f'{out}/{name.replace("FOT-", "").split()[0].lower()}.ttf'; fb.save(o); print(o, len(gl), a, e)
if __name__ == '__main__': main(*sys.argv[1:])
