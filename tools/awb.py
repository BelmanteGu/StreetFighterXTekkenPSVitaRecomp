"""awb.py <file.acb> [out folder [cue ...]]: the ATRAC9 sounds of a CRI bank ("#EMZ" around it or not) as WAVs named by their cues."""
import sys, os, struct, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import emz
SZ = {0: '>B', 1: '>b', 2: '>H', 3: '>h', 4: '>I', 5: '>i', 6: '>Q', 7: '>q', 8: '>f', 10: '>I', 11: '>2I'}
def utf(b):   # a CRI "@UTF" table -> its rows
    assert b[:4] == b'@UTF'; n = struct.unpack_from('>I', b, 4)[0]; b = b[8:8 + n]; _, ro, so, do, _, nc, rl, nr = struct.unpack_from('>HHIIIHHI', b, 0); p, cols = 24, []
    s = lambda o: b[so + o:b.index(b'\0', so + o)].decode('latin1')
    def rd(t, o):
        v = struct.unpack_from(SZ[t], b, o); return s(v[0]) if t == 10 else b[do + v[0]:do + v[0] + v[1]] if t == 11 else v[0]
    for _ in range(nc):
        f, no = b[p], struct.unpack_from('>I', b, p + 1)[0]; p += 5; c = None
        if f >> 4 & 3 == 3: c = rd(f & 15, p); p += struct.calcsize(SZ[f & 15])
        cols.append((s(no), f >> 4, f & 15, c))
    out = []
    for r in range(nr):
        o, row = ro + r * rl, {}
        for n, st, t, c in cols:
            if st & 7 == 5: row[n] = rd(t, o); o += struct.calcsize(SZ[t])
            else: row[n] = c
        out.append(row)
    return out
def bank(p):   # -> {cue: ATRAC9 file}
    h = utf(emz.unpack(p)[0])[0]; T = {k: utf(h[k]) if h[k] else [] for k in ('CueTable', 'CueNameTable', 'WaveformTable', 'SynthTable', 'TrackTable', 'SequenceTable', 'CommandTable')}; d = h['AwbFile']; out = {}
    if not d: return out
    osz, isz, n, al = d[5], d[6], *struct.unpack_from('<IH', d, 8); t = 16 + isz * n; off = [int.from_bytes(d[t + osz * i:t + osz * i + osz], 'little') for i in range(n + 1)]
    ids = [int.from_bytes(d[16 + isz * i:16 + isz * i + isz], 'little') for i in range(n)]; u16 = lambda b: struct.unpack(f'>{len(b) // 2}H', b)
    def wave(kind, i, deep=0):
        if deep > 8: return None
        if kind == 1: return T['WaveformTable'][i]['Id']
        if kind == 2:
            r = u16(T['SynthTable'][i]['ReferenceItems']); return next((w for a, b in zip(r[::2], r[1::2]) if (w := wave(a, b, deep + 1)) is not None), None)
        if kind == 3:
            for k in u16(T['SequenceTable'][i]['TrackIndex']):   # a track's event commands: 0x07d0/0x07d3 u8 size, then (kind, index)
                c = T['CommandTable'][T['TrackTable'][k]['EventIndex']]; c = next(v for v in c.values() if isinstance(v, bytes)); q = 0
                while q + 3 <= len(c):
                    op, z = struct.unpack_from('>HB', c, q)
                    if op in (0x7d0, 0x7d3) and z >= 4: return wave(*struct.unpack_from('>2H', c, q + 3), deep + 1)
                    q += 3 + z
    for r in T['CueNameTable']:
        c = T['CueTable'][r['CueIndex']]; w = wave(c['ReferenceType'], c['ReferenceIndex'])
        if w in ids: k = ids.index(w); out[r['CueName']] = d[(off[k] + al - 1) // al * al:off[k + 1]]
    return out
if __name__ == '__main__':
    b = bank(sys.argv[1]); want = sys.argv[3:]
    for k, v in b.items():
        if len(sys.argv) > 2 and (not want or k in want): os.makedirs(sys.argv[2], exist_ok=True); subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', '-', f'{sys.argv[2]}/{k}.wav'], input=v)
    print(len(b), 'cues', ' '.join(f'{k}:{len(v)}' for k, v in b.items())[:3000])
