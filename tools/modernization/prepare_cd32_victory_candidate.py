"""Qualify only the four missing CD32 victory rasters; preserve existing art."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import shutil

from audit_cd32_census import BANKS
from audit_m1p3_scene import player_slots
from prepare_player_catalog import indices, signature


def prepare(base, snapshots, out):
    assert not out.exists(), 'Preserve previous candidates'
    original = json.loads((base/'candidate-manifest.json').read_text())
    manifest = copy.deepcopy(original)
    digest, size, height = BANKS[0]
    bank = (snapshots/(digest+'.bin')).read_bytes()
    assert len(bank) == size and hashlib.sha256(bank).hexdigest() == digest
    assert dict(format=1, segment=0, sha256=digest) in manifest['player_catalog']['native_resources']
    slots = [s for s in player_slots() if s['format'] == 1 and s['type'] == 0
             and s['sheet'] in (0x38, 0x41, 0x9f)]
    assert len(slots) == 16
    evidence, added = [], []
    for slot in slots:
        assert slot['segment'] == 0 and slot['role'] == 1
        key = tuple(slot[k] for k in ('format', 'type', 'sheet', 'frame'))
        pose = next(p for p in manifest['player_catalog']['poses']
                    if tuple(p[k] for k in ('format', 'type', 'sheet', 'frame')) == key)
        width = (slot['columns']-1)*16
        raw = indices(bank, slot['offset'], width, slot['rows'], 1, height)
        assert any(raw) and pose['assets']
        sig = signature(raw, width, slot['rows'])
        if sig not in pose['native_signatures']:
            assert slot['sheet'] == 0x41 and slot['frame'] in (2, 3, 4, 5)
            pose['native_signatures'].append(sig)
            added.append(slot['frame'])
        evidence.append(dict(slot, resource_sha256=digest, layout_height=height,
                             native_signature=sig, assets=pose['assets']))
    assert sorted(added) == [2, 3, 4, 5]
    shutil.copytree(base, out)
    (out/'candidate-manifest.json').write_text(json.dumps(manifest, indent=2)+'\n')
    (out/'victory-qualification.json').write_text(json.dumps(evidence, indent=2)+'\n')
    print(f'Prepared density={manifest["density"]}: 16 source slots, 4 signatures; no new art/resources')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('base', 'snapshots', 'out'):
        parser.add_argument('--'+name, type=Path, required=True)
    args = parser.parse_args()
    prepare(args.base, args.snapshots, args.out)
