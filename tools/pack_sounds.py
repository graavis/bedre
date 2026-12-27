"""Cuts the listening-test files into single hits and packs them as assets/factory.zip.
Usage: pack_sounds.py <folder with kickN/snareN/hatN/tomN/cymN/extN .wav or .mp3>
Hits keep their level: the files carry the balance between the drums."""
import io, os, subprocess, sys, zipfile
import numpy as np, soundfile as sf
SR = 44100
KITS = ['Mauss','Guļamistaba','Skumji','Garāža','Demo','Ļoti sūdīgs','Rūsa','Slotiņas','Plate','Pagrabs','Traks','Studija']
# source prefix, drum id, (file name, start in seconds, longest length) per hit
CUTS = {
  'kick': ('kick', [(f'{i+1}', .1 + i, .93) for i in range(4)]),
  'snare': ('snare', [(f'{i+1}', .1 + i, .93) for i in range(4)]),
  'hat': ('hat', [(f'closed {i+1}', .1 + i, .93) for i in range(4)] + [('open 1', 4.1, 1.35)]),
  'tom': ('tom', [(f'{n} {k+1}', .1 + 2 * j + k, .93) for j, n in enumerate(('low', 'mid', 'high')) for k in (0, 1)]),
  'cym': ('cym', [(f'{n} {k+1}', .1 + 3 * (2 * j + k), 2.85) for j, n in enumerate(('crash', 'ride')) for k in (0, 1)]),
  'ext': ('perc', [(f'{n} {k+1}', .1 + 2 * j + k, .93) for j, n in enumerate(('stick', 'sound')) for k in (0, 1)]),
}
def load(folder, n):
    p = next(q for q in (f'{folder}/{n}.wav', f'{folder}/{n}.mp3') if os.path.exists(q))
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-ar', str(SR), '-c:a', 'pcm_f32le', '-f', 'wav', '-'], capture_output=True, check=True).stdout
    i = raw.index(b'data') + 8; ch = int.from_bytes(raw[22:24], 'little')
    x = np.frombuffer(raw[i:i + (len(raw) - i) // (4 * ch) * 4 * ch], 'f4').reshape(-1, ch).astype(float)
    m = int(np.argmax(np.abs(x[:4000]).max(1)))      # the marker click, always 20 ms in
    return x[max(0, m - 882):]
def trim(x):
    pk = np.abs(x).max(1); top = pk.max()
    a = int(np.argmax(pk > top * .02)); a = max(0, a - 22)     # start right on the hit
    loud = np.nonzero(pk > top * .0004)[0]; e = min(len(x), loud[-1] + 400)
    x = x[a:e].copy(); f = min(300, len(x) // 4); x[-f:] *= np.linspace(1, 0, f)[:, None]; return x, a
out = zipfile.ZipFile(sys.argv[2] if len(sys.argv) > 2 else 'assets/factory.zip', 'w', zipfile.ZIP_STORED)
total = 0
for pre, (drum, cuts) in CUTS.items():
    for k in range(12):
        z = load(sys.argv[1], f'{pre}{k}'); info = []
        for name, t, ln in cuts:
            a = int((t - .02) * SR); h = z[a:a + int(ln * SR)]
            if len(h) < 2000 or np.abs(h).max() < .003: info.append('MISSING ' + name); continue
            x, on = trim(h); 
            if x.shape[1] == 2 and np.abs(x[:, 0] - x[:, 1]).max() < 2e-3: x = x[:, :1]
            pk = np.abs(x).max()
            b = io.BytesIO(); sf.write(b, np.clip(x, -1, .99997), SR, format='FLAC', subtype='PCM_24')
            out.writestr(f'{k}/{drum}/{name}.flac', b.getvalue()); total += len(x) * x.shape[1] * 4
            info.append(f'{on/44.1-20:.0f}ms/{len(x)/SR:.2f}s/{pk:.2f}/{x.shape[1]}')
        print(pre, k, *info)
out.close(); print('decoded MB', total / 1e6)
