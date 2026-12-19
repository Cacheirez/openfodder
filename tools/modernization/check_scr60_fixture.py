"""SCR60.1: verify private CD32 data and pin one camera-only diagnostic fixture.

No commercial bytes, absolute paths or new sprite signatures enter the report.
This selects a fixture, not a qualification of the original M2P1 mission.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MAP_SHA = 'f6133c12c0fbe40998348943f764c0ca84f7b0cd9d488d8587acb09c468df618'
# Camera pixels, before fixed-point encoding; holds and reversals are intentional.
ROUTE = [(16, 0), (31, 0), (32, 0), (64, 0), (64, 15), (64, 16),
         (64, 64), (96, 96), (128, 128), (128, 128), (96, 96),
         (16, 0), (416, 0), (432, 0), (432, 351), (16, 351), (16, 0)]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def verify(data):
    source = (ROOT / 'Source/Versions_Files.hpp').read_text()
    body = re.search(r'const std::vector<sFile> mAmigaCD32Files\s*=\s*\{([\s\S]*?)\n\};', source).group(1)
    expected = {n.lower(): h.upper().zfill(32) for n, h in
                re.findall(r'\{\s*"([^"]+)"\s*,\s*"([0-9A-Fa-f]+)"', body)}
    if len(expected) != 266:
        raise ValueError('CD32 reference manifest changed')
    files = {p.name.lower(): p for p in data.iterdir() if p.is_file()}
    fingerprints = {}
    for name, md5 in expected.items():
        raw = files[name].read_bytes()
        if hashlib.md5(raw).hexdigest().upper() != md5:
            raise ValueError('CD32 reference mismatch: ' + name)
        fingerprints[name] = sha(raw)
    raw = files['mapm2.map'].read_bytes()
    if sha(raw) != MAP_SHA:
        raise ValueError('fixture map identity changed')
    w, h = int.from_bytes(raw[84:86], 'big'), int.from_bytes(raw[86:88], 'big')
    if (w, h) != (46, 36) or len(raw) != 96 + 2*w*h:
        raise ValueError('fixture map geometry')
    campaign = data.parent.parent / 'Campaigns/Cannon Fodder.ofc'
    c = json.loads(campaign.read_text())
    phase = c['Missions'][1]['Phases'][0]
    if phase['MapName'].lower() != 'mapm2':
        raise ValueError('campaign selection')
    # Amiga: origin X=1 tile, width excludes both border columns; camera 288x225.
    bounds = [16, 0, 16 + (w-2)*16 - 288, h*16 - 225]
    if bounds != [16, 0, 432, 351]:
        raise ValueError('native camera bounds changed')
    for x, y in ROUTE:
        if not (bounds[0] <= x <= bounds[2] and bounds[1] <= y <= bounds[3]):
            raise ValueError('route outside native camera bounds')
    resources = ['mapm2.map', 'mapm2.spt', 'junbase.blk', 'junsub0.blk',
                 'junarmy.lbm', 'juncopt.lbm']
    # Only identities, not SPT entries or map/atlas contents, are published.
    return dict(schema=1, block='SCR60.1', status='PASS fixture identity and route',
                verified_cd32_files=len(expected),
                resource_set_sha256=sha(json.dumps(fingerprints, sort_keys=True).encode()),
                fixture=dict(id='SCR60-CD32-MAPM2-CAMERA-v1', kind='private diagnostic',
                             source_phase='CD32 Cannon Fodder M2P1',
                             phase_name=phase['Name'], map_tiles=[w, h],
                             camera_view=[288, 225], native_camera_bounds=bounds,
                             initial_camera=[16, 0], route_pixels=ROUTE,
                             route_sha256=sha(json.dumps(ROUTE, separators=(',', ':')).encode()),
                             resources={n: fingerprints[n] for n in resources},
                             campaign_sha256=sha(campaign.read_bytes()),
                             terrain='verified classic; mapm1 HD patch disabled',
                             actors='not instantiated in camera baseline; existing qualified ordered fixtures are complementary controls'),
                control=dict(implementation='PrepareTerrain/RasterizeTerrain',
                             native_source_sha256=sha((ROOT/'Source/Utils/TerrainDraw.hpp').read_bytes()),
                             probe='tools/modernization/validate_scr60_native.cpp',
                             status='run native probe separately; no image equivalence claimed here'),
                limitations=['No live M2P1 qualification, victory or human acceptance',
                             'Long route segments are discontinuities, not compatible temporal pairs',
                             'Actor/sombra/occlusion controls remain mandatory in SCR60.2',
                             'Only source cadence audited; effective wall-clock cadence pending SCR60.3-4'])


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data', type=Path, required=True)
    p.add_argument('--out', type=Path, required=True)
    a = p.parse_args()
    if a.out.resolve().is_relative_to(a.data.resolve()):
        p.error('report must remain outside original data')
    result = verify(a.data)
    a.out.write_text(json.dumps(result, indent=2, ensure_ascii=False)+'\n', encoding='utf-8')
    print(result['status'], 'files=', result['verified_cd32_files'], 'samples=', len(ROUTE))
