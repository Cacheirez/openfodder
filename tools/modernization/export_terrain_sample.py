"""Package the C++ grass export without painting or modifying the master.

PNG serialization and diagnostic measurements only; no runtime binding.
GPL-3.0-or-later.
"""
import argparse
import hashlib
import json
import statistics
import subprocess
from pathlib import Path
from PIL import Image
from prepare_walk_art_review import png


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_exact(path, data):
    if path.exists() and path.read_bytes() != data:
        raise ValueError(f'Preserve differing artifact: {path.name}')
    path.write_bytes(data)


def export(args):
    folder = args.out.resolve()
    source = folder/'source.png'
    before = sha(source)
    subprocess.run([str(args.exe.resolve()), str(source), str(folder), str(args.candidate.resolve())], check=True)
    assets = []
    for density in (8, 12):
        size = 16*density
        raw = folder/f'grass-000-{density}x.rgba'
        data = raw.read_bytes()
        assert len(data) == size*size*4 and set(data[3::4]) == {255}
        picture = raw.with_suffix('.png')
        write_exact(picture, png(size, size, data))
        assert Image.open(picture).tobytes() == data
        asset = json.loads(subprocess.check_output([str(args.asset_builder.resolve()), str(picture),
                           str(raw), f'grass-000-{density}x', '16', '16', str(density)]))
        assert asset['sha256'] == sha(raw)
        def delta(a, b):
            return sum(abs(data[a*4+c]-data[b*4+c]) for c in range(3))/3
        metrics = dict(
            horizontal_wrap=statistics.mean(delta(y*size, y*size+size-1) for y in range(size)),
            vertical_wrap=statistics.mean(delta(x, (size-1)*size+x) for x in range(size)),
            horizontal_internal=statistics.mean(delta(y*size+x, y*size+x+1) for y in range(size) for x in range(size-1)),
            vertical_internal=statistics.mean(delta(y*size+x, (y+1)*size+x) for y in range(size-1) for x in range(size)))
        asset.update(png_sha256=sha(picture), opaque=True,
                     edge_rgb_mae={k:round(v, 3) for k,v in metrics.items()})
        assets.append(asset)
    raw = folder/'contrast-12x.rgba'
    data = raw.read_bytes()
    assert len(data) == 1176*576*4
    write_exact(folder/'contrast-12x.png', png(1176, 576, data))
    assert Image.open(folder/'contrast-12x.png').tobytes() == data
    raw.unlink()  # This exact reproducible diagram buffer only; master untouched.
    assert sha(source) == before
    manifest = json.loads((args.candidate/'candidate-manifest.json').read_text())
    contrast_ids = ('s7-f0-12', 'enemy-v2-walk-42-f0-12x')
    body = [a for a in manifest['assets'] if a['id'] in contrast_ids]
    shadow_ids = [a['ground_shadow']['asset'] for a in body]
    contrast = [a for a in manifest['assets'] if a['id'] in (*contrast_ids, *shadow_ids)]
    result = dict(schema=1, status='PASS technical export only; Miguel visual review pending',
        sample=dict(format='Amiga', tile_id=0, logical_size=[16,16], origin=[0,0], family='low grass'),
        source=dict(file='source.png', sha256=before, size=Image.open(source).size,
                    generator='built-in image_gen', provenance='New texture; C01 style reference only. No native commercial graphics input.'),
        prompt=dict(file='prompt.txt', sha256=sha(folder/'prompt.txt')),
        export=dict(policy='Integer box average over entire immutable opaque master; no crop/edge edits',
                    tool='tools/modernization/export_terrain_sample.cpp', assets=assets),
        contrast=dict(file='contrast-12x.png', size=[1176,576], sha256=sha(folder/'contrast-12x.png'),
                      assets=contrast, meaning='Two 3x3 repetitions at exact 12x; right has approved body/shadow assets. Static diagram, not an engine screenshot.'),
        limitations=['No runtime bindings, terrain replacement, performance claims or playable acceptance',
                     'Border MAE is descriptive, not proof of invisible repetition/seams',
                     'Only grass sample; no new paths/water/obstacles',
                     'Scroll/16:9/memory caps unchanged'])
    write_exact(folder/'manifest.json', (json.dumps(result, indent=2, ensure_ascii=False)+'\n').encode())
    print('PASS immutable master, 2 opaque derivatives, exact PNG/RGBA hashes and approved contrast assets')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('out', 'exe', 'candidate', 'asset-builder'):
        parser.add_argument('--'+name, type=Path, required=True)
    export(parser.parse_args())
