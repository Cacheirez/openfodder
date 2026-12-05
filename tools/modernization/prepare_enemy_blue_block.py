"""One explicitly selected direction/family per invocation; preserve previous art.

reference -> paint -> inspect review.png -> finish. No runtime activation.
"""
import argparse
import json
from pathlib import Path
from PIL import Image, ImageDraw
from prepare_enemy_blue import ROOT, prepare
from export_enemy_blue import export
from register_enemy_blue import register, REGISTRY

BUILDERS = Path('C:/Users/migue/.codex/visualizations/2026/11/06/01a1b328-fed4-7e22-8351-edd56f133b83/openfodder-d3-crops')


def label(pose):
    return f"s{pose['sheet']:02x}-f{pose['frame']}" if 'sheet' in pose else f"f{pose['frame']}"


def reference(out, block, family, sheet, frames, also_sheet=None):
    assert not out.exists(), 'Preserve previous block'
    old = json.loads((ROOT/'assets/modernization/enemy-v2-pose-art.json').read_text(encoding='utf-8'))
    sheets = {sheet} if also_sheet is None else {sheet, also_sheet}
    poses = [p for p in old['poses'] if p['family'] == family and p['sheet'] in sheets and p['frame'] in frames]
    assert 0 < len(poses) <= 3 and {p['frame'] for p in poses} == set(frames), 'Explicit audited poses only, at most three'
    out.mkdir()
    description = dict(block=block, family=family, sheet=sheet,
        poses=[dict(sheet=p['sheet'], frame=p['frame'], original=p['manifest']) for p in poses])
    (out/'block.json').write_text(json.dumps(description, indent=2)+'\n')
    canvas = Image.new('RGB', (320*len(poses), 580), (66, 66, 66)); draw = ImageDraw.Draw(canvas)
    for i, pose in enumerate(poses):
        path = ROOT/pose['manifest']; m = json.loads(path.read_text(encoding='utf-8'))
        image = Image.open(path.parent/'source.png').convert('RGBA').crop(m['export']['crop'])
        image.thumbnail((310, 520)); canvas.paste(image, (320*i, 30), image)
        draw.text((320*i+5, 5), f"{pose['sheet']:02X}/F{pose['frame']}", fill='white')
    canvas.save(out/'input-reference.png')
    return description


def paint(out, helmet, protected, textile=None):
    block = json.loads((out/'block.json').read_text())
    known = json.loads(REGISTRY.read_text(encoding='utf-8'))['poses'] if REGISTRY.exists() else []
    for pose in block['poses']:
        original = ROOT/pose['original']; m = json.loads(original.read_text(encoding='utf-8'))
        reusable = next((e for e in known if e['original_source_sha256'] == m['source']['sha256']), None)
        if reusable:
            config = json.loads((ROOT/reusable['config']).read_text())
            config.update(source=(original.parent/'source.png').relative_to(ROOT).as_posix(),
                qualified_master_reuse=reusable['directory'])
            key = label(pose); path = out/f'mask-{key}.json'
            path.write_text(json.dumps(config, indent=2)+'\n')
            prepare(path, out/key)
            # Reuse is justified by exact original bytes, not by a similar pose.
            from prepare_enemy_blue import sha
            assert sha(out/key/'source.png') == reusable['source_sha256'], 'Qualified master reuse drift'
            export(original, out/key, BUILDERS)
            continue
        l, t, r, b = m['export']['crop']; w, h = r-l, b-t
        def polygon(points):
            return [[round(l+x*w), round(t+y*h)] for x, y in points]
        # A thrown/held item moves between frames. Never use one equipment
        # exclusion across an animation when that would freeze uniform pixels.
        frame_helmet = helmet[str(pose['frame'])] if isinstance(helmet, dict) else helmet
        frame_protected = protected.get(str(pose['frame']), []) if isinstance(protected, dict) else protected
        frame_textile = textile[str(pose['frame'])] if isinstance(textile, dict) else textile
        config = dict(source=(original.parent/'source.png').relative_to(ROOT).as_posix(),
            source_sha256=m['source']['sha256'], helmet=[polygon(frame_helmet)] if frame_helmet else [],
            textile=[polygon(p) for p in (frame_textile if frame_textile is not None else [[(0, 0), (1, 0), (1, 1), (0, 1)]])],
            protected_polygons=[polygon(p) for p in frame_protected])
        key = label(pose); path = out/f'mask-{key}.json'
        path.write_text(json.dumps(config, indent=2)+'\n')
        prepare(path, out/key)
        export(original, out/key, BUILDERS)
    review(out)
    return dict(block=block['block'], poses=len(block['poses']), status='Inspect review.png before finish')


def review(out):
    block = json.loads((out/'block.json').read_text()); panels = []
    for pose in block['poses']:
        key = label(pose)
        m = json.loads((out/key/'export/manifest.json').read_text())
        formats = list(dict.fromkeys(tuple(a.get('native_formats', [])) for a in m['assets']))
        for variant in formats:
            panels.append((pose, key, m, variant))
    count = len(panels)
    canvas = Image.new('RGB', ((count+1)*200, 425), (78, 86, 66)); draw = ImageDraw.Draw(canvas)
    for i, (pose, key, m, variant) in enumerate(panels):
        suffix = ' PC' if variant == (0,) else ' Amiga' if variant == (1,) else ''
        draw.text((i*200+5, 10), f"{pose.get('sheet',block['sheet']):02X}/F{pose['frame']}"+suffix, fill='white')
        for density, top in ((12, 40), (8, 255)):
            a = next(a for a in m['assets'] if a['density'] == density and tuple(a.get('native_formats', [])) == variant)
            image = Image.open(out/key/'export'/Path(a['file']).with_suffix('.png'))
            canvas.paste(image, (i*200+(192-image.width)//2, top), image)
    image = Image.open(ROOT/'assets/modernization/soldier-c01/uniform-sample/c01-verde-a-12x.png')
    canvas.paste(image, (count*200, 40), image); draw.text((count*200+5, 10), 'C01 congelado', fill='white')
    canvas.save(out/'review.png')


def finish(out, next_task):
    block = json.loads((out/'block.json').read_text())
    for pose in block['poses']:
        key = label(pose)
        register(ROOT/pose['original'], out/key, out/f'mask-{key}.json')
    registry = json.loads(REGISTRY.read_text(encoding='utf-8'))
    evidence = dict(block=block['block'], status='PASS exact pixel/geometry invariants and internal visual inspection; Miguel gameplay pending',
        counts=registry['counts'], poses=block['poses'], review=(out/'review.png').relative_to(ROOT).as_posix(),
        guarantees=['Original masters/derivatives preserved', 'Master/derivative alpha identical',
            'Reproducible mask, outside-mask and protected pixels identical',
            'Native contracts/crop/placement retained', 'Frozen protagonists and independent shadows untouched'], next=next_task)
    evidence_name = block['block'].lower().replace('.', '-')+'.json'
    (ROOT/'docs/modernization/evidence'/evidence_name).write_text(json.dumps(evidence, indent=2)+'\n')
    for name in ('PLAN_TRABAJO.md', 'CONTINUIDAD.md'):
        path = ROOT/'docs/modernization'/name; text = path.read_text(encoding='utf-8')
        marker = '- **Azul oscuro — progreso actual:**'
        line = f"{marker} {registry['counts']['poses']}poses/{registry['counts']['derivatives']}derivados cualificados; último microbloque{block['block']} PASS técnico e inspección interna, sin aceptación jugando. Originales/candidatos anteriores intactos. [Evidencia](evidence/{evidence_name})."
        if marker in text:
            start = text.index(marker); end = text.index('\n', start); text = text[:start]+line+text[end:]
        else:
            start = text.index('- **E3.BLUE.'); text = text[:start]+line+'\n'+text[start:]
        marker = '- **Siguiente tarea única:**' if name == 'PLAN_TRABAJO.md' else '- **Siguiente trabajo según el plan:**'
        start = text.index(marker); end = text.index('\n', start)
        text = text[:start]+marker+' '+next_task+text[end:]
        path.write_text(text, encoding='utf-8')
    return evidence['counts']


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('action', choices=('reference', 'paint', 'finish'))
    p.add_argument('--out', required=True, type=Path)
    p.add_argument('--block'); p.add_argument('--family')
    p.add_argument('--sheet', type=lambda v: int(v, 0)); p.add_argument('--frames', type=int, nargs='+')
    p.add_argument('--also-sheet', type=lambda v: int(v, 0), help='Same direction/family, exact authored reuse only')
    p.add_argument('--helmet', default='[]', help='Normalized polygon JSON; empty for no helmet material')
    p.add_argument('--protected', default='[]', help='Normalized protected polygons JSON')
    p.add_argument('--next')
    a = p.parse_args(); out = a.out.resolve()
    if a.action == 'reference':
        result = reference(out, a.block, a.family, a.sheet, a.frames, a.also_sheet)
    elif a.action == 'paint':
        result = paint(out, json.loads(a.helmet), json.loads(a.protected))
    else:
        assert a.next, 'One explicit next task required'
        result = finish(out, a.next)
    print(json.dumps(result))
