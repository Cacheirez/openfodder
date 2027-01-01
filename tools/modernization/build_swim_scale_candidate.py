"""Build an isolated native-validation candidate for one reviewed swim direction."""
import argparse
import copy
import json
import shutil
from pathlib import Path
from prepare_enemy_blue import sha


def build(previous, package, out):
    assert not out.exists(), 'Preserve every previous candidate'
    changes=[]
    for frame in (0,1):
        path=package/f'f{frame}/manifest.json';m=json.loads(path.read_text())
        assert m['pose']['sheet']==0x5c and m['pose']['frame']==frame
        assert m['export']['native']==m['previous_art_export']['native']
        assert sha((path.parent/m['source']['file']).resolve())==m['source']['sha256']
        changes.extend((path.parent,a) for a in m['assets'])
    assert len(changes)==4
    out.mkdir(parents=True)
    result={}
    for density in (8,12):
        base=previous/f'{density}x';target=out/f'{density}x'
        old=json.loads((base/'candidate-manifest.json').read_text());revised=copy.deepcopy(old)
        selected={a['id']:(p,a) for p,a in changes if a['density']==density}
        assert len(selected)==2
        shutil.copytree(base,target)
        for a in revised['assets']:
            if a['id'] not in selected:continue
            directory,replacement=selected.pop(a['id'])
            assert all(a[k]==replacement[k] for k in ('width','height','density','file'))
            assert sha(directory/replacement['file'])==replacement['sha256']
            shutil.copyfile(directory/replacement['file'],target/a['file'])
            a['sha256']=replacement['sha256']
        assert not selected
        for key in ('version','density','bindings','player_catalog','enemy_catalog'):
            assert revised[key]==old[key]
        assert len(revised['assets'])==473
        assert all(sha(target/a['file'])==a['sha256'] for a in revised['assets'])
        (target/'candidate-manifest.json').write_text(json.dumps(revised,indent=2)+'\n')
        result[str(density)]=dict(manifest_sha256=sha(target/'candidate-manifest.json'),
            modified_descriptors=2,assets=473,asset_bytes=sum(a['width']*a['height']*density*density*4 for a in revised['assets']))
        assert result[str(density)]['asset_bytes']<=64*1024*1024
    (out/'prototype-summary.json').write_text(json.dumps(result,indent=2)+'\n')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('previous','package','out'):p.add_argument('--'+name,type=Path,required=True)
    a=p.parse_args();print(json.dumps(build(a.previous,a.package,a.out)))
