"""Audit CF1 blood contracts; extracted commercial pixels remain in a private directory."""
import argparse
import hashlib
import json
import re
from collections import Counter
from pathlib import Path
from PIL import Image
from check_sprite_table_lengths import ARRAY, COMMENT, check
from prepare_player_catalog import indices, signature

ROOT = Path(__file__).resolve().parents[2]


def audit(workspace, private_out):
    assert not private_out.exists(), 'Preserve previous evidence'
    private_out.mkdir(parents=True)
    result = dict(schema=1, scope='CF1 independent blood type23 sheet0x96 F0..3', frames=[])
    decoded = {}
    for fmt, platform in enumerate(('PC', 'Amiga')):
        text = (ROOT / 'Source' / platform / f'SpriteData_{platform}.hpp').read_text()
        _, tables = check(text)
        name = tables[f'mSpriteSheetTypes_InGame_{platform}'][0x96]
        body = next(body for n, _, body in ARRAY.findall(text) if n == name)
        rows = [r.split(',') for r in re.findall(r'\{([^{}]+)\}', COMMENT.sub('', body))]
        assert len(rows) == 4
        directory = workspace / f'player-harvest-{platform.lower()}' / 'snapshots'
        banks = {}
        for path in directory.glob('*.json'):
            meta = json.loads(path.read_text())
            if meta.get('segment') != 1 or meta.get('format') != fmt:
                continue
            data = (directory / meta['resource_file']).read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            assert digest == meta['resource_sha256']
            banks[digest] = meta, data
        assert banks, 'No verified retained native bank'
        for bank, (meta, data) in sorted(banks.items()):
            for frame, fields in enumerate(rows):
                offset, width, height = int(fields[0], 0), 16, int(fields[5], 0)
                assert int(fields[4], 0) == (16 if fmt == 0 else 2)
                assert height == 6 and int(fields[7], 0) == int(fields[8], 0) == 0
                palette = int(fields[6], 0) if fmt == 0 else 0
                raw = indices(data, offset, width, height, fmt, meta['layout_height'])
                decoded[fmt, frame] = raw
                rgba = bytes(v for value in raw for v in (
                    (meta['colors'][palette+value] >> 16) & 255,
                    (meta['colors'][palette+value] >> 8) & 255,
                    meta['colors'][palette+value] & 255, 255 if value else 0))
                image = Image.frombytes('RGBA', (width, height), rgba)
                image.save(private_out / f'{platform.lower()}-f{frame}.png')
                result['frames'].append(dict(format=fmt, frame=frame, offset=offset,
                    width=width, height=height, palette=palette, resource_sha256=bank,
                    signature=signature(raw, width, height), bbox=image.getbbox(),
                    nonzero=sum(bool(x) for x in raw), counts=dict(Counter(raw)),
                    colors={str(v): f'{meta["colors"][palette+v]:06x}' for v in set(raw) if v}))
    assert all(decoded[0, f] == decoded[1, f] for f in range(4)), 'Platform masks differ'
    result['pc_amiga_indices_equal'] = True
    result['source_contract'] = dict(offset=[3, -8], initial_height='copy parent',
        movement='fixed XY; height decremented each logical update while nonzero',
        lifetime='field_12 initial/reset 1; four frames, nominal two logical updates each',
        order='eSprite_Draw_OnTop', shadow='none created; Clear resets mHasShadow and owner',
        sources=['Source/Sprites/Sprite_Effects.cpp:249', 'Source/Sprites/Sprite_Effects.cpp:598',
                 'Source/Sprites/Sprite_Core.cpp:1715', 'Source/Sprites.cpp:786'],
        pending=['CD32 retained bank/runtime', 'HD ordered composition and clipping', 'Miguel visual review'])
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--workspace', type=Path, required=True)
    parser.add_argument('--private-out', type=Path, required=True)
    parser.add_argument('--evidence', type=Path, required=True)
    args = parser.parse_args()
    result = audit(args.workspace, args.private_out)
    args.evidence.write_text(json.dumps(result, indent=2) + '\n')
    print(f'PASS {len(result["frames"])} native contracts; PC/Amiga masks equal; native PNGs private')
