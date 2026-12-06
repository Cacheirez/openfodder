"""Audit the CF1 type6/0x96 blood impact without modifying gameplay or art."""
import hashlib
import json
from pathlib import Path
from check_final_timer_equivalence import function
from check_sprite_table_lengths import ARRAY, COMMENT, check
import re

ROOT = Path(__file__).resolve().parents[2]


def audit():
    native_path = ROOT/'docs/modernization/evidence/blood-contract-v1.json'
    native = json.loads(native_path.read_text(encoding='utf-8'))
    assert len(native['frames']) == 8 and native['pc_amiga_indices_equal']
    for fmt, platform in enumerate(('PC', 'Amiga')):
        text = (ROOT/f'Source/{platform}/SpriteData_{platform}.hpp').read_text(encoding='utf-8')
        _, tables = check(text)
        name = tables[f'mSpriteSheetTypes_InGame_{platform}'][0x96]
        body = next(b for n, _, b in ARRAY.findall(text) if n == name)
        rows = [r.split(',') for r in re.findall(r'\{([^{}]+)\}', COMMENT.sub('', body))]
        assert len(rows) == 4
        for frame, fields in enumerate(rows):
            old = next(r for r in native['frames'] if r['format'] == fmt and r['frame'] == frame)
            assert int(fields[0], 0) == old['offset']
            assert (old['width'], old['height']) == (16, 6)
            assert int(fields[4], 0) == (16 if fmt == 0 else 2)
            assert int(fields[5], 0) == 6 and int(fields[7], 0) == int(fields[8], 0) == 0
            assert set(old['colors']) and set(old['colors']) <= {'14', '15'}, 'No embedded shadow indices expected'
    routes = {}
    for file, result_type, name in (
        ('Source/Sprites/Sprite_Projectiles.cpp', 'void', 'Sprite_Handle_Bullet'),
        ('Source/Sprites/Sprite_Projectiles.cpp', 'int16', 'Sprite_Create_Bullet'),
        ('Source/Sprites/Sprite_Projectiles.cpp', 'int16', 'Sprite_Projectile_Collision_Check'),
        ('Source/Sprites/Sprite_Effects.cpp', 'void', 'Sprite_Handle_BloodTrail'),
    ):
        text = (ROOT/file).read_text(encoding='utf-8')
        code = function(text, result_type+' cFodder::'+name+'(')
        routes[name] = dict(file=file, line=text[:text.index(code)].count('\n')+1,
                            sha256=hashlib.sha256(code.encode()).hexdigest())
        if name == 'Sprite_Handle_Bullet':
            assert all(s in code for s in ('mSheetIndex = 0x96;', 'field_43 = 1;',
                'mDrawOrder = eSprite_Draw_OnTop;', 'mPosX -= 4;', 'mPosY -= 3;',
                'mFrameIndex >= 4', 'loc_19DB0:', 'field_12 = 0;'))
            assert 'Sprite_Create_Shadow' not in code and 'Sprite_Create_BloodTrail' not in code
            assert 'mHeight =' not in code and 'mHeightFixed =' not in code
        if name == 'Sprite_Create_Bullet':
            assert all(s in code for s in ('mSpriteType = eSprite_Bullet;',
                'mHeightFixed = pSprite->mHeightFixed;', 'mHeight += 6;',
                'mRowsToSkip = 0;', 'mOwnerSprite = pSprite;'))
            assert 'Sprite_Create_Shadow' not in code and 'mHasShadow' not in code
    clear = (ROOT/'Source/Sprites.cpp').read_text(encoding='utf-8')
    assert 'mHasShadow = 0;' in clear
    return dict(schema=1, scope='CF1 bullet blood impact type6/sheet0x96 F0..3 only',
        status='PASS source/native-table audit; new art and integrated gameplay pending',
        native_evidence=dict(file=str(native_path.relative_to(ROOT)),
            sha256=hashlib.sha256(native_path.read_bytes()).hexdigest(),
            reuse='Exactly the same sheet/frame resource as type23; reuse qualified bank signatures, no new commercial pixels in Git',
            frames=native['frames']), routes=routes,
        contract=dict(identity='The existing bullet sprite changes sheet; no new child blood sprite',
            entry='Collision route with field_43=1; position minus(4,3), frame0 and OnTop; not every collision is a human/body hit',
            lifetime='F0 at hit; subsequent logical handler calls advance F1,F2,F3 then destroy; no field_12 reset to1 as type23 does',
            height='Bullet copies firing actor height then adds6 at creation; impact does not decrement height',
            owner='Retained shooter owner; do not re-anchor to target or invent body attachment',
            geometry='Native16x6; inherited signed geometry, height/crop and view clipping preserved',
            shadow='No independent shadow created on audited bullet/impact path; native sheet contains only red indices14/15 and transparent0, no embedded ground shadow',
            layers='Keep original OnTop command position in operation sequence, alpha/zero/same-colour occlusion and Save/Restore; no final-scene overlay',
            variants='Single native sequence; no directional metadata or RNG changes proposed',
            exclusions='Type6 sheets0x7f/0x9d, spear/vehicle handlers sharing0x96 and every type23 blood command stay outside impact scope'),
        integration=dict(current='NativeBloodCatalog only accepts type23; type6/0x96 is validated classic in hybrid resolver',
            proposed='Dedicated opt-in type6/0x96 catalog using verified resource/provenance checks; no changes to simulation handlers',
            required='Native/corrupt resource rejection, budgets, classic independence, ordered composition/edges/occlusions, H3 and pertinent sanitizers/CI; gameplay review separate'),
        limits=['PC/Amiga verified metadata reused; commercial CD32 runtime not exercised',
                'Ground/no-human impact branches and other projectile sheets remain classical',
                'Static audit is not visual or full-campaign acceptance'])


if __name__ == '__main__':
    result = audit()
    path = ROOT/'docs/modernization/evidence/bullet-impact-contract-v1.json'
    path.write_text(json.dumps(result, indent=2)+'\n', encoding='utf-8')
    print('PASS:8 shared native slots; bullet impact identity/timing/height/shadow audited; no runtime changes')
