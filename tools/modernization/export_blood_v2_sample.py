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


def export(source, builders, work, out, frame=0, shared_crop=None, direction='right', effect_kind='blood', variant='A'):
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
    assert direction in ('right', 'left')
    assert effect_kind in ('blood', 'impact')
    assert variant in ('A', 'B') and (variant == 'A' or effect_kind == 'impact')
    assert effect_kind != 'impact' or direction == 'right', 'Impact keeps native sequence; no directional variants'
    bx = 1 if direction == 'left' else 3
    out.mkdir(parents=True)
    work.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, out/'source.png')
    assets, checks = [], []
    for d in (8, 12):
        name = f'effect-blood-left-96-f{frame}-{d}x' if direction == 'left' else f'effect-blood-v2-96-f{frame}-{d}x'
        if effect_kind == 'impact':
            name = f'effect-impact-96-f{frame}-{d}x' if variant == 'A' else f'effect-impact-b-96-f{frame}-{d}x'
        header = work/f'{name}.hpp'
        subprocess.run([str(builders/'openfodder_batch_builder.exe'), str(source), str(header), str(d),
                        'BloodSample', *map(str, crop), str(bx), '12', '6'], check=True)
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
        assert bx*d <= box[0] < box[2] <= (bx+12)*d and 0 <= box[1] < box[3] <= 6*d
        assets.append(result)
        checks.append(dict(density=d, size=decoded.size, bbox=box, alpha_area=round(sum(decoded.getchannel('A').getdata())/255/d/d, 3)))
    assert sha(source) == sha(out/'source.png')
    manifest = dict(status='F0 revised artistic sample only; not activated; Miguel visual review pending',
        pose=dict(type=23, sheet=150, frame=frame), assets=assets, bindings=[],
        source=dict(file='source.png', sha256=sha(source), size=master.size, mode=master.mode,
                    generator='built-in image_gen; original alpha preserved'),
        export=dict(builder='existing C++ batch and ordered asset builders', crop=crop,
                    logical_size=[16, 6], native_paint_bbox=frames[0]['bbox'],
                    revised_hd_paint_box=dict(x=bx, y=0, width=12, height=6),
                    authorization='Miguel05-12: two-direction prototype' if direction == 'left' else 'Miguel04-12: more exaggerated comic bleeding, almost spurts',
                    contract='Native command origin, geometry, height, emission and logical clock unchanged; HD paint extent deliberately larger',
                    cast_shadow='none'), checks=checks)
    if direction == 'left':
        manifest['status'] = 'Left F0 artistic reference only; proposed HD offset not implemented; Miguel review pending'
        manifest['export']['direction'] = 'left'
        manifest['export']['local_root'] = [13, 6]
        manifest['export']['proposed_hd_offset'] = [-10, 0]
        manifest['export']['common_root'] = [3, 6]
        manifest['export']['contract'] = '16x6 asset; left paint x1..13; proposed offset(-10,0) preserves root(3,6). Not engine-integrated.'
    if effect_kind == 'impact':
        manifest['status'] = 'Impact F0 artistic sample only; not activated; Miguel review pending'
        manifest['pose']['type'] = 6
        manifest['export']['authorization'] = 'Miguel06-12: impact audit, first sample and integration after approved reference'
        manifest['export']['native_contract'] = 'docs/modernization/evidence/bullet-impact-contract-v1.json'
        manifest['export']['contract'] = 'Native type6/0x96 command geometry, position, height, OnTop order and one-frame-per-update clock retained; sample not integrated'
        if variant == 'B':
            manifest['status'] = 'Impact cycle B F0 artistic sample only; not activated; Miguel review pending'
            manifest['pose']['variant'] = 1
            manifest['export']['effect_variant'] = 'B'
            manifest['export']['authorization'] = 'Miguel06-12: two complete impact cycles; B reference before further art/integration'
    (out/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n')
    print(json.dumps(dict(source_sha256=manifest['source']['sha256'], checks=checks)))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('source', 'builders', 'work', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    p.add_argument('--frame', type=int, choices=range(4), default=0)
    p.add_argument('--crop', type=int, nargs=4)
    p.add_argument('--direction', choices=('right', 'left'), default='right')
    p.add_argument('--effect-kind', choices=('blood', 'impact'), default='blood')
    p.add_argument('--variant', choices=('A', 'B'), default='A')
    a = p.parse_args()
    export(a.source, a.builders, a.work, a.out, a.frame, a.crop, a.direction, a.effect_kind, a.variant)
