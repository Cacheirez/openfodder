"""Selective navy uniform revision; never change original alpha or protected pixels.

GPL-3.0-or-later. Polygon coordinates are authoring pixels, not game geometry.
Only explicitly selected packages are processed; this does not enable game art.
"""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageChops, ImageDraw

ROOT = Path(__file__).resolve().parents[2]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def polygon_mask(size, polygons):
    mask = Image.new('L', size)
    draw = ImageDraw.Draw(mask)
    for polygon in polygons:
        draw.polygon([tuple(p) for p in polygon], fill=255)
    return mask


def gate(value, lo, full_lo, full_hi, hi):
    if value <= lo or value >= hi:
        return 0
    return round(255 * min(1, (value-lo)/(full_lo-lo), (hi-value)/(hi-full_hi)))


def masks(source, config):
    h, s, v = source.convert('HSV').split()
    hue_gate = config.get('hue_gate', [20, 25, 55, 68])
    assert len(hue_gate) == 4 and all(a < b for a, b in zip(hue_gate, hue_gate[1:])), 'Invalid hue gate'
    chroma = ImageChops.multiply(h.point([gate(i, *hue_gate) for i in range(256)]),
                                s.point([gate(i, 6, 12, 68, 96) for i in range(256)]))
    chroma = ImageChops.multiply(chroma, v.point([0 if i < 24 else 255 for i in range(256)]))
    chroma = ImageChops.multiply(chroma, source.getchannel('A').point([0 if i < 16 else 255 for i in range(256)]))
    protect = polygon_mask(source.size, config['protected_polygons'])
    chroma = ImageChops.multiply(chroma, ImageChops.invert(protect))
    regions = {name: polygon_mask(source.size, config[name]) for name in ('helmet', 'textile')}
    # One transform per pixel: overlapping authoring polygons must not introduce
    # an artificial textile-coloured seam across the helmet brim.
    regions['textile'] = ImageChops.multiply(regions['textile'], ImageChops.invert(regions['helmet']))
    return {name: ImageChops.multiply(chroma, region) for name, region in regions.items()}, protect


def recolour(source, config):
    selected, protect = masks(source, config)
    luminance = source.convert('RGB').convert('L')
    result = source.copy()
    # Match the approved ImageGen navy while retaining the original painted folds.
    for name, factors in [('helmet', (.70, .84, 1.08)), ('textile', (.57, .76, 1.11))]:
        channels = [luminance.point([min(255, round(i*f)) for i in range(256)]) for f in factors]
        target = Image.merge('RGBA', (*channels, source.getchannel('A')))
        result = Image.composite(target, result, selected[name])
    mask = ImageChops.lighter(*selected.values())
    assert result.getchannel('A').tobytes() == source.getchannel('A').tobytes(), 'Alpha changed'
    delta = ImageChops.difference(source, result)
    changed = ImageChops.lighter(ImageChops.lighter(delta.getchannel('R'), delta.getchannel('G')), delta.getchannel('B'))
    changed = changed.point([0] + [255]*255)
    assert changed.getbbox(), 'No uniform pixels changed'
    assert ImageChops.multiply(changed, ImageChops.invert(mask.point([0]+[255]*255))).getbbox() is None, 'Outside mask'
    assert ImageChops.multiply(changed, protect).getbbox() is None, 'Protected region changed'
    return result, mask, dict(changed_pixels=sum(changed.histogram()[1:]),
        mask_sha256=hashlib.sha256(mask.tobytes()).hexdigest(),
        alpha_sha256=hashlib.sha256(source.getchannel('A').tobytes()).hexdigest(),
        alpha_identical=True, protected_identical=True, outside_mask_identical=True)


def prepare(config_path, out):
    assert not out.exists(), 'Preserve previous revisions'
    config = json.loads(config_path.read_text(encoding='utf-8'))
    source_path = ROOT / config['source']
    assert sha(source_path) == config['source_sha256'], 'Original master changed'
    source = Image.open(source_path).convert('RGBA')
    result, mask, evidence = recolour(source, config)
    out.mkdir(parents=True)
    result.save(out/'source.png')
    mask.save(out/'uniform-mask.png')
    evidence.update(source=config['source'], original_sha256=sha(source_path),
        revised_sha256=sha(out/'source.png'), size=list(source.size),
        config_sha256=sha(config_path), status='Exact pixel invariants PASS; internal visual inspection required')
    (out/'recolour.json').write_text(json.dumps(evidence, indent=2)+'\n', encoding='utf-8')
    return evidence


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--config', required=True, type=Path)
    p.add_argument('--out', required=True, type=Path)
    args = p.parse_args()
    print(json.dumps(prepare(args.config, args.out)))
