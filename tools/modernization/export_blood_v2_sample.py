"""Export the requested exaggerated F0 inside the unchanged 16x6 native command.

Unlike V1's tiny native paint box, V2 explicitly uses a larger HD paint box.
Only artwork coverage changes; the native descriptor, placement and clock do not.
"""
import argparse
import hashlib
import json
import re
import shutil
import subprocess
from pathlib import Path
from PIL import Image
from prepare_walk_art_review import png

ROOT = Path(__file__).resolve().parents[2]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def export(source, builders, work, out, frame=0, shared_crop=None):
    assert not out.exists(), 'Preserve previous samples and masters'
    master = Image.open(source)
    assert master.mode == 'RGBA'
    crop = master.getchannel('A').point(lambda a: 255 if a >= 16 else 0).getbbox()
    assert crop
    if shared_crop is not None:
        left, top, right, bottom = shared_crop
        assert 0 <= left <= crop[0] < crop[2] <= right <= master.width
        assert 0 <= top <= crop[1] < crop[3] <= bottom <= master.height
        crop = tuple(shared_crop)
    native = json.loads((ROOT/'docs/modernization/evidence/blood-contract-v1.json').read_text())
    frames = [r for r in native['frames'] if r['frame'] == frame]
    assert len(frames) == 2 and all((r['width'], r['height']) == (16, 6) for r in frames)
    assert frames[0]['bbox'] == frames[1]['bbox']
    out.mkdir(parents=True)
    work.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, out/'source.png')
    assets, checks = [], []
    for d in (8, 12):
        name = f'effect-blood-v2-96-f{frame}-{d}x'
        header = work/f'{name}.hpp'
        subprocess.run([str(builders/'openfodder_batch_builder.exe'), str(source), str(header), str(d),
                        'BloodSample', *map(str, crop), '3', '12', '6'], check=True)
        values = [int(v) for v in re.findall(r'(\d+)u', header.read_text())]
        assert len(values) == 16*14*d*d
        rgba = bytes(v for c in values for v in ((c >> 16) & 255, (c >> 8) & 255, c & 255, c >> 24))
        shift = 8*d*16*d*4
        assert not any(rgba[:shift])
        rgba = rgba[shift:]
        assert len(rgba) == 16*6*d*d*4
        picture, raw = out/f'{name}.png', out/f'{name}.rgba'
        picture.write_bytes(png(16*d, 6*d, rgba))
        result = json.loads(subprocess.check_output([str(builders/'openfodder_ordered_asset_builder.exe'),
            str(picture), str(raw), name, '16', '6', str(d)]))
        assert raw.read_bytes() == rgba and sha(raw) == result['sha256']
        decoded = Image.open(picture)
        assert decoded.size == (16*d, 6*d) and decoded.tobytes() == rgba
        box = decoded.getbbox()
        assert 3*d <= box[0] < box[2] <= 15*d and 0 <= box[1] < box[3] <= 6*d
        assets.append(result)
        checks.append(dict(density=d, size=decoded.size, bbox=box, alpha_area=round(sum(decoded.getchannel('A').getdata())/255/d/d, 3)))
    assert sha(source) == sha(out/'source.png')
    manifest = dict(status='F0 revised artistic sample only; not activated; Miguel visual review pending',
        pose=dict(type=23, sheet=150, frame=frame), assets=assets, bindings=[],
        source=dict(file='source.png', sha256=sha(source), size=master.size, mode=master.mode,
                    generator='built-in image_gen; original alpha preserved'),
        export=dict(builder='existing C++ batch and ordered asset builders', crop=crop,
                    logical_size=[16, 6], native_paint_bbox=frames[0]['bbox'],
                    revised_hd_paint_box=dict(x=3, y=0, width=12, height=6),
                    authorization='Miguel04-12: more exaggerated comic bleeding, almost spurts',
                    contract='Native command origin, geometry, height, emission and logical clock unchanged; HD paint extent deliberately larger',
                    cast_shadow='none'), checks=checks)
    (out/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n')
    print(json.dumps(dict(source_sha256=manifest['source']['sha256'], checks=checks)))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('source', 'builders', 'work', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    p.add_argument('--frame', type=int, choices=range(4), default=0)
    p.add_argument('--crop', type=int, nargs=4)
    a = p.parse_args()
    export(a.source, a.builders, a.work, a.out, a.frame, a.crop)
