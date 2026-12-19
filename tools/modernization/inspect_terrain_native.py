"""Private diagnostic decode of an Amiga terrain snapshot; never publish native art.

Canonical full tiles are references, not a replacement for cropped native draws.
The effective surface mirrors TerrainDraw.hpp's cropped-plane stepping and OR.
GPL-3.0-or-later.
"""
import argparse
import hashlib
import json
from collections import Counter
from pathlib import Path
from PIL import Image, ImageDraw


def inspect(snapshot, output):
    data = json.loads(snapshot.read_text())
    if data['format'] != 1:
        raise ValueError('This focused probe decodes Amiga only')
    name = data['base_file']
    if Path(name).name != name:
        raise ValueError('Atlas must be next to snapshot')
    bank = (snapshot.parent/name).read_bytes()
    if len(bank) != data['base_bytes'] or hashlib.sha256(bank).hexdigest() != data['base_sha256']:
        raise ValueError('Atlas size/hash mismatch')
    w, h = data['surface_width'], data['surface_height']
    if not (16 <= w <= 1024 and 16 <= h <= 1024 and len(data['tiles']) <= 1024):
        raise ValueError('Diagnostic surface limit')
    palette = [(c >> 16 & 255, c >> 8 & 255, c & 255) for c in data['colors']]
    output.mkdir(parents=True, exist_ok=False)
    counts = Counter(t['id'] for t in data['tiles'])
    canonical = {}
    pixels = bytearray(w*h)
    for tile in data['tiles']:
        key, sx, sy = tile['id'], tile['start_x'], tile['start_y']
        if not (0 <= sx < 16 and 0 <= sy < 16 and (key+1)*128 <= len(bank)):
            raise ValueError('Invalid native tile geometry')
        if key not in canonical:
            indices = [sum(((bank[key*128+p*32+y*2+x//8] >> (7-x%8)) & 1) << p
                           for p in range(4)) for y in range(16) for x in range(16)]
            image = Image.new('RGB', (16, 16)); image.putdata([palette[i] for i in indices])
            canonical[key] = image
            image.save(output/f'tile-{key:03d}.png')
        source = key*128+sy*2
        for plane in range(4):
            for row in range(sy, 16):
                bits = (int.from_bytes(bank[source:source+2], 'big') << sx) & 65535
                source += 2
                for x in range(sx, 16):
                    pos = (tile['y']+row-sy)*w+tile['x']+x
                    if not 0 <= pos < len(pixels):
                        raise ValueError('Native destination overflow')
                    if bits & 32768:
                        pixels[pos] |= 1 << plane
                    bits = (bits << 1) & 65535
    surface = Image.new('RGB', (w, h)); surface.putdata([palette[i] for i in pixels])
    surface.save(output/'effective-terrain.png')
    sheet = Image.new('RGB', (10*96, ((len(counts)+9)//10)*92), '#202020')
    draw = ImageDraw.Draw(sheet)
    for n, key in enumerate(sorted(counts)):
        x, y = n%10*96, n//10*92
        sheet.paste(canonical[key].resize((64,64), Image.Resampling.NEAREST), (x,y))
        draw.text((x,y+65), f'{key} x{counts[key]}', fill='white')
    sheet.save(output/'visible-tiles.png')
    result = dict(base_sha256=data['base_sha256'], base_bytes=len(bank),
                  atlas_full_tiles=len(bank)//128, draws=len(data['tiles']), distinct=len(counts),
                  tile_counts=dict(sorted(counts.items())),
                  full_interior_ids=sorted({t['id'] for t in data['tiles'] if not t['start_x'] and not t['start_y']}),
                  effective_indices_sha256=hashlib.sha256(pixels).hexdigest(),
                  status='Private native diagnostic only; not an HD publication or artistic acceptance')
    (output/'summary.json').write_text(json.dumps(result, indent=2)+'\n')
    print(f"Decoded {len(counts)} distinct / {len(data['tiles'])} drawn tiles; atlas {len(bank)//128} full tiles; {w}x{h}")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--snapshot', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    inspect(args.snapshot, args.output)
