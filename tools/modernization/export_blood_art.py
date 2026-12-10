"""Export the three authorized CF1 blood masters through the existing C++ builders."""
import argparse
import json
from pathlib import Path
from export_player_pose import export


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('atlas', 'builders', 'work', 'out'):
        p.add_argument('--'+key, type=Path, required=True)
    p.add_argument('--sources', type=Path, nargs=3, required=True)
    a = p.parse_args()
    contracts = [(fmt, 23, 0x96, frame) for fmt in (0, 1) for frame in range(4)]
    for frame, source in enumerate(a.sources, 1):
        out = a.out / f'f{frame}'
        export(source, a.atlas, 0x96, frame, 23, 'blood', out,
               a.builders, a.work / f'f{frame}', contract_rows=contracts, asset_prefix='effect')
        manifest = out / 'manifest.json'
        data = json.loads(manifest.read_text())
        data['status'] = 'Authorized blood effect artwork; exact export; gameplay review pending'
        manifest.write_text(json.dumps(data, indent=2)+'\n')
