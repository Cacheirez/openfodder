"""Register an explicitly inspected blue package without changing the old registry."""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageChops
from prepare_enemy_blue import ROOT, recolour, sha

REGISTRY = ROOT/'assets/modernization/enemy-blue-pose-art.json'


def replacement_for_asset(old, assets):
    matches = [a for a in assets if a['id'] == old['id']]
    if not matches:
        # The first three sample exports used an isolated preview ID prefix.
        matches = [a for a in assets if all(a[k] == old[k] for k in ('density', 'width', 'height'))
                   and a.get('native_formats') == old.get('native_formats')]
    assert len(matches) == 1, 'Ambiguous/missing replacement; never collapse native formats'
    new = matches[0]
    assert new.get('native_formats') == old.get('native_formats'), 'Native format changed'
    return new


def register(original_path, blue_dir, config_path):
    original = json.loads(original_path.read_text(encoding='utf-8'))
    revised = json.loads((blue_dir/'export/manifest.json').read_text(encoding='utf-8'))
    config = json.loads(config_path.read_text(encoding='utf-8'))
    assert original['pose'] == revised['pose']
    assert original['export'] == revised['export'], 'Geometry/anchors/native signatures changed'
    source = Image.open(original_path.parent/'source.png').convert('RGBA')
    expected, mask, evidence = recolour(source, config)
    actual = Image.open(blue_dir/'source.png').convert('RGBA')
    assert actual.tobytes() == expected.tobytes(), 'Recolour is not reproducible'
    assert sha(original_path.parent/'source.png') == config['source_sha256']
    assert sha(blue_dir/'source.png') == revised['source']['sha256']
    items = []
    for old in original['assets']:
        new = replacement_for_asset(old, revised['assets'])
        assert all(old[k] == new[k] for k in ('width', 'height', 'density'))
        raw = blue_dir/'export'/new['file']
        old_raw = original_path.parent/old['file']
        assert sha(old_raw) == old['sha256'] and sha(raw) == new['sha256']
        assert len(raw.read_bytes()) == len(old_raw.read_bytes())
        assert raw.read_bytes()[3::4] == old_raw.read_bytes()[3::4], 'Derivative alpha changed'
        items.append(dict(original_id=old['id'], original_sha256=old['sha256'],
            file=raw.relative_to(ROOT).as_posix(), sha256=sha(raw), density=old['density'],
            width=old['width'], height=old['height'], alpha_identical=True))
    entry = dict(original_manifest=original_path.relative_to(ROOT).as_posix(),
        config=config_path.relative_to(ROOT).as_posix(), directory=blue_dir.relative_to(ROOT).as_posix(),
        original_source_sha256=config['source_sha256'], source_sha256=sha(blue_dir/'source.png'),
        pose=original['pose'], assets=items, checks=evidence,
        internal_visual='Inspected; not Miguel final gameplay acceptance')
    registry = json.loads(REGISTRY.read_text(encoding='utf-8')) if REGISTRY.exists() else dict(
        schema=1, uniform='approved dark navy, E01/v2 identity', approval='Miguel: sí, ese color está bien (2026-12-02)',
        status='Progressive uniform correction; original E01/v2 registry remains intact', poses=[])
    assert not any(e['original_manifest'] == entry['original_manifest'] for e in registry['poses']), 'Already registered'
    registry['poses'].append(entry)
    registry['poses'].sort(key=lambda e: (e['pose']['sheet'], e['pose']['frame'], e['original_manifest']))
    registry['counts'] = dict(poses=len(registry['poses']), derivatives=sum(len(e['assets']) for e in registry['poses']))
    REGISTRY.write_text(json.dumps(registry, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')
    return registry['counts']


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for arg in ('original', 'blue', 'config'):
        p.add_argument('--'+arg, required=True, type=Path)
    a = p.parse_args()
    print(json.dumps(register(a.original.resolve(), a.blue.resolve(), a.config.resolve())))
