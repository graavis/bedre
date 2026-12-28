"""Packs grooves/source/lib.json into assets/grooves.bin.
Layout, little endian: u8 groups, then each name; u16 families, then per family: name, u8 group, u16 bpm, u8 beats per bar, u8 beat unit (4 or 8),
u8 blocks, then per block: u8 section, u8 bars, u16 notes, then per note: u16 tick (96 a beat), u8 note, u8 velocity.
A name is one length byte and UTF-8 text."""
import json, struct, sys
d = json.load(open(sys.argv[1])); S = ['intr', 'vers', 'chor', 'fill', 'brea', 'endi']; G = []
for x in d:
    if x['group'] not in G: G.append(x['group'])
s = lambda t: bytes([len(t.encode())]) + t.encode()
o = bytes([len(G)]) + b''.join(map(s, G)) + struct.pack('<H', len(d)); n = 0; over = 0
for x in d:
    sig = (6, 8) if x['blurb'].startswith('6/8') else (x['bl'], 4)     # lib.json counts a 6/8 bar as 3 quarter notes
    o += s(x['name']) + struct.pack('<BHBBB', G.index(x['group']), round(x['bpm']), *sig, len(x['parts']))
    for p in x['parts']:
        L = p['b'] * x['bl'] * 96; N = sorted(p['n']); over += sum(a >= L or a < 0 for a, _, _ in N); N = [q for q in N if 0 <= q[0] < L]
        o += struct.pack('<BBH', S.index(p['k'].lower()[:4]), p['b'], len(N)) + b''.join(struct.pack('<HBB', int(a), b, max(1, min(127, int(v)))) for a, b, v in N); n += 1
open('assets/grooves.bin', 'wb').write(o); print(len(d), n, len(o), 'dropped', over)
