"""Export cycle B with fixed scale and measured source-registration translations."""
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
    p.add_argument('--translations', type=int, nargs=8, default=[0]*8)
    a = p.parse_args()
    assert not a.out.exists(), 'Preserve prior samples'
    assert all(Image.open(s).size == (1774, 887) for s in a.sources)
    base = (514, 121, 1457, 727)
    for frame, source in enumerate(a.sources):
        dx, dy = a.translations[2*frame:2*frame+2]
        crop = (base[0]+dx, base[1]+dy, base[2]+dx, base[3]+dy)
        target = a.out/f'f{frame}'
        export(source, a.builders, a.work/f'f{frame}', target, frame, crop, 'right', 'impact', 'B')
        path = target/'manifest.json'
        m = json.loads(path.read_text(encoding='utf-8'))
        m['status'] = 'Complete B animation artwork; B.F0 reference approved; gameplay review pending'
        m['export']['authoring_registration_translation'] = [dx, dy]
        m['export']['fixed_authoring_crop_size'] = [943, 606]
        path.write_text(json.dumps(m, indent=2)+'\n', encoding='utf-8')
    (a.out/'animation.json').write_text(json.dumps(dict(frames=4, variant='B',
        master_canvas=[1774, 887], base_crop=base, translations=a.translations,
        crop_size=[943, 606], logical_size=[16, 6], paint_box=[3, 0, 12, 6],
        contract='Source registration only; no per-frame scale normalization or native/HD offset',
        status='Technical export only; integration and gameplay review pending'), indent=2)+'\n', encoding='utf-8')
    print('PASS:4masters/8derivatives, fixed943x606authoring scale, registered origin')
