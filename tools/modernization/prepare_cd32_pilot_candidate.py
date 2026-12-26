"""Prepare private CD32 M1P1 contracts from recovered, unchanged approved art.

Only observed bodies plus the required eight-direction walk are extended.
Unobserved CC/guard changes remain rejected; no blanket CD32 slot admission.
Native banks, metadata and the resulting candidate must remain private.
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import shutil

from prepare_ground_shadows import require_cd32_ground_shadows

from audit_cd32_census import audit, BANKS
from audit_m1p3_scene import player_slots
from generate_enemy_pose_table import contracts as enemy_slots
from prepare_player_catalog import indices, signature


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def prepare(base, snapshots, out):
    assert not out.exists(), 'Preserve every previous candidate'
    original = json.loads((base/'candidate-manifest.json').read_text())
    density = original['density']
    assert original['version'] == 4 and density in (8, 12)
    require_cd32_ground_shadows(original)
    census, observed = audit(snapshots, base)
    assert census['metadata'] == 32, 'Inspect any new census before changing scope'
    manifest = copy.deepcopy(original)
    data = {}
    for segment, (digest, size, height) in BANKS.items():
        path = snapshots/(digest+'.bin')
        assert path.stat().st_size == size and sha(path) == digest
        data[segment] = path.read_bytes()
    tables = {'player_catalog': player_slots(), 'enemy_catalog': enemy_slots()}
    lookups = {name: {tuple(r[k] for k in ('format','type','sheet','frame')):r
                     for r in rows} for name, rows in tables.items()}
    poses = {name: {tuple(r[k] for k in ('format','type','sheet','frame')):r
                   for r in manifest[name]['poses']} for name in tables}
    selected = {name: set() for name in tables}
    for row in observed:
        if row['role']:
            name = 'enemy_catalog' if row['role'] in (2,4,6) else 'player_catalog'
            selected[name].add(tuple(row[k] for k in ('format','type','sheet','frame')))
    for name, rows in tables.items():
        for row in rows:
            walk = ((row['type'] == 0 and 0 <= row['sheet'] <= 7) or
                    (row['type'] == 5 and 0x42 <= row['sheet'] <= 0x49))
            if row['format'] == 1 and walk and row['frame'] <= 2:
                selected[name].add(tuple(row[k] for k in ('format','type','sheet','frame')))
    assert [len(selected[n]) for n in tables] == [24, 28]
    evidence, negative = [], []
    added = {}

    def native_row(slot, name, assets=None):
        digest, _, height = BANKS[slot['segment']]
        width = (slot['columns']-1)*16
        raw = indices(data[slot['segment']], slot['offset'], width, slot['rows'], 1, height)
        return dict(slot, catalog=name, resource_sha256=digest, resource_file=digest+'.bin',
                    layout_height=height, native_signature=signature(raw,width,slot['rows']),
                    no_write=not any(raw), assets=assets or {})

    for name in tables:
        catalog = manifest[name]
        for segment, (digest, _, _) in BANKS.items():
            resource = dict(format=1, segment=segment, sha256=digest)
            assert resource not in catalog['native_resources']
            catalog['native_resources'].append(resource)
        added[name] = 0
        for key in sorted(selected[name]):
            slot, pose = lookups[name][key], poses[name][key]
            row = native_row(slot, name, pose['assets'])
            assert not slot.get('invisible') and not row['no_write'] and pose['assets']
            if name == 'enemy_catalog':
                assert not pose['no_write_signatures']
            sig = row['native_signature']
            if sig not in pose['native_signatures']:
                pose['native_signatures'].append(sig)
                added[name] += 1
            evidence.append(row)
    # Associated native elements retain their captured offsets and actual layout.
    for row in observed:
        if row['role']:
            continue
        evidence.append(dict(format=1, type=row['type'], sheet=row['sheet'], frame=row['frame'],
            segment=row['segment'], offset=row['offset'], frame_offset=row['frame_offset'],
            columns=row['columns'], rows=row['rows'], modX=row['mod_x'], modY=row['mod_y'],
            palette=row['palette'], role=0, person=row['person'], animation=row['animation'],
            catalog='associated', resource_sha256=row['resource_sha256'],
            resource_file=row['resource_file'], layout_height=row['layout_height'],
            native_signature=row['native_signature'], no_write=row['native_empty'], assets={}))
    # Existing independent shadows: synthetic source-table composition cases,
    # explicitly distinct from shadows actually observed in gameplay.
    for name in tables:
        for sheet, frame in ((0x8d,2),(0x97,0),(0x97,1)):
            key = (1,22,sheet,frame)
            slot, pose = lookups[name][key], poses[name][key]
            row = native_row(slot,name,pose['assets'])
            assert row['native_signature'] in pose['native_signatures'] and not row['no_write']
            row['coverage_kind'] = 'synthetic existing independent shadow; gameplay not observed'
            evidence.append(row)
    # The four actual CD32 rasters equal the already qualified independent effects.
    for name in ('blood_catalog', 'impact_catalog'):
        for pose in manifest[name]['poses']:
            if pose['format'] != 1:
                continue
            slot = dict(format=1, type=pose['type'], sheet=150, frame=pose['frame'],
                segment=1, offset=2272+pose['frame']*2, columns=2, rows=6,
                modX=0, modY=0, palette=0, role=0)
            row = native_row(slot, name, pose['assets'])
            assert not row['no_write'] and row['native_signature'] in pose['native_signatures']
            for key in ('direction','variant'):
                if key in pose:
                    row[key] = pose[key]
            evidence.append(row)
    assert len(evidence) == 92 and added == dict(player_catalog=24, enemy_catalog=0)
    # Explicitly prove that the two dangerous demo/CD32 classification changes
    # were not admitted just because their bank was verified.
    for name, key in [('player_catalog',(1,0,0xcc,0)), ('enemy_catalog',(1,5,0xdc,0))]:
        row = native_row(lookups[name][key], name)
        assert not row['no_write']
        assert row['native_signature'] not in poses[name][key]['native_signatures']
        negative.append(row)
    assert manifest['assets'] == original['assets']
    for name in ('blood_catalog','impact_catalog'):
        assert manifest[name] == original[name]
    total = sum(a['width']*a['height']*density*density*4 for a in manifest['assets'])
    assert total <= 64*1024*1024
    for asset in manifest['assets']:
        assert Path(asset['file']).name == asset['file']
        assert sha(base/asset['file']) == asset['sha256']
    shutil.copytree(base, out)
    for name, value in [('candidate-manifest.json',manifest), ('cd32-native-evidence.json',evidence),
                        ('cd32-negative-evidence.json',negative)]:
        (out/name).write_text(json.dumps(value,indent=2)+'\n')
    summary = dict(status='Prepared private candidate; runtime/composition qualification PENDING',
        density=density, assets=len(manifest['assets']), rgba_bytes=total,
        evidence_rows=len(evidence), body_contracts=52, associated_contracts=18,
        effect_contracts=16, synthetic_independent_shadow_contracts=6,
        added_signatures=added, protected_unqualified_cases=2,
        manifest_sha256=sha(out/'candidate-manifest.json'), artwork_unchanged=True,
        limitations=['Only observed bodies and the complete walk extended to CD32',
                     'No CD32 CC/guard/vehicle/water/airborne qualification inferred',
                     'No visual acceptance or successful mission victory claimed'])
    (out/'cd32-preparation.json').write_text(json.dumps(summary,indent=2)+'\n')
    print(json.dumps(summary))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('base','snapshots','out'):
        parser.add_argument('--'+key,type=Path,required=True)
    args = parser.parse_args()
    prepare(args.base,args.snapshots,args.out)
