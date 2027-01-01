"""Export four immutable masters through one shared authoring crop and placement."""
import argparse
import json
from pathlib import Path
from PIL import Image
from export_blood_v2_sample import export


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sources', type=Path, nargs=4, required=True)
    for key in ('builders', 'work', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    p.add_argument('--direction', choices=('right', 'left'), default='right')
    p.add_argument('--effect-kind', choices=('blood', 'impact'), default='blood')
    a = p.parse_args()
    images = [Image.open(path) for path in a.sources]
    assert len({im.size for im in images}) == 1, 'No independent canvas normalization'
    boxes = [im.getchannel('A').point(lambda alpha: 255 if alpha >= 16 else 0).getbbox() for im in images]
    assert all(boxes)
    common = [min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes)]
    assert not a.out.exists(), 'Preserve older exports'
    for frame, source in enumerate(a.sources):
        target = a.out/f'f{frame}'
        export(source, a.builders, a.work/f'f{frame}', target, frame, common, a.direction, a.effect_kind)
        path = target/'manifest.json'
        data = json.loads(path.read_text())
        data['status'] = 'Complete '+a.direction+' animation artwork; F0 reference approved; gameplay acceptance pending'
        data['export']['shared_animation_crop'] = True
        path.write_text(json.dumps(data, indent=2)+'\n')
    (a.out/'animation.json').write_text(json.dumps(dict(frames=4, densities=[8, 12], master_canvas=images[0].size,
        shared_crop=common, placement=dict(x=1 if a.direction=='left' else 3, y=0, width=12, height=6), direction=a.direction, logical_size=[16, 6],
        native_clock='unchanged; engine selects F0..3', status='Technical export; Miguel gameplay review pending'), indent=2)+'\n')
    print(json.dumps(dict(shared_crop=common, frames=4, derivatives=8)))
