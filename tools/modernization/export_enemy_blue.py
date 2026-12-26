"""Rebuild reviewed blue pixels with the exact geometry of an existing package."""
import argparse
import copy
import json
import re
import subprocess
import tempfile
from pathlib import Path
from PIL import Image
from prepare_enemy_blue import ROOT, sha


def placement_for_asset(export_plan, asset):
    if 'placements_by_format' not in export_plan:
        return export_plan['placement']
    formats = asset.get('native_formats')
    assert formats in ([0], [1]), 'Format-specific placement requires one explicit native format'
    return export_plan['placements_by_format'][str(formats[0])]


def export(original_path, blue_dir, builders):
    original = json.loads(original_path.read_text(encoding='utf-8'))
    assert sha(original_path.parent/'source.png') == original['source']['sha256']
    out = blue_dir/'export'
    assert not out.exists(), 'Preserve previous export'
    m = copy.deepcopy(original)
    e = m['export']; source = blue_dir/'source.png'
    assert Image.open(source).size == tuple(original['source']['size'])
    out.mkdir()
    m['source'].update(file='../source.png', sha256=sha(source),
        generator='Authorized deterministic selective navy mask; original master retained')
    m['uniform_revision'] = dict(original_manifest=original_path.relative_to(ROOT).as_posix(),
        original_source_sha256=original['source']['sha256'], method='Approved selective navy mask')
    if 'authoring_reuse' in m:
        m['original_authoring_reuse'] = m.pop('authoring_reuse')
    with tempfile.TemporaryDirectory(prefix='openfodder-blue-export-') as scratch:
        for asset in m['assets']:
            p = placement_for_asset(e, asset)
            d = asset['density']; width = asset['width']; height = asset['height']
            header = Path(scratch)/'pixels.hpp'
            subprocess.run([str(builders/'openfodder_batch_builder.exe'), str(source), str(header), str(d), 'PlayerPose',
                *map(str,e['crop']), str(p['x']), str(p['width']), str(p['height'])], check=True,
                stdout=subprocess.DEVNULL)
            values = [int(v) for v in re.findall(r'(\d+)u', header.read_text())]
            assert len(values) == 16*14*d*d
            rgba = bytes(v for c in values for v in ((c>>16)&255, (c>>8)&255, c&255, c>>24))
            shift = (14-p['y']-p['height'])*d*16*d*4
            assert shift >= 0 and not any(rgba[:shift])
            rgba = (rgba[shift:]+bytes(shift))[:width*height*d*d*4]
            old = original_path.parent/asset['file']
            assert sha(old) == asset['sha256']
            assert len(rgba) == len(old.read_bytes()) and rgba[3::4] == old.read_bytes()[3::4], 'Alpha/geometry drift'
            raw = out/asset['file']; raw.write_bytes(rgba)
            Image.frombytes('RGBA', (width*d, height*d), rgba).save(raw.with_suffix('.png'))
            asset['sha256'] = sha(raw)
    m['status'] = 'Selective approved navy correction; internal inspection required; no gameplay acceptance'
    (out/'manifest.json').write_text(json.dumps(m,indent=2)+'\n', encoding='utf-8')
    return dict(pose=m['pose'], derivatives=len(m['assets']), exact_alpha=True)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ('original', 'blue', 'builders'):
        p.add_argument('--'+arg, required=True, type=Path)
    a = p.parse_args()
    print(json.dumps(export(a.original.resolve(), a.blue.resolve(), a.builders.resolve())))
