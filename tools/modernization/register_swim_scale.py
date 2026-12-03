"""Publish one internally inspected existing swimming direction and its concise relay."""
import argparse
import json
import re
from pathlib import Path
from prepare_enemy_blue import ROOT, sha
from reframe_swimming_pose import pose_manifest

REGISTRY=ROOT/'assets/modernization/swimming-scale-art.json'


def finish(package, block, next_task, approval=False, replace=False):
    registry=json.loads(REGISTRY.read_text()) if REGISTRY.exists() else dict(schema=1,
        approval='Miguel20261203: Veo bien la escala de los soldados en agua; reference enemyD2prototype',
        scope='Existing32swimposes only; no new family or simulation changes',poses=[])
    items=[]
    for frame in (0,1):
        path=package/f'f{frame}/manifest.json';m=json.loads(path.read_text())
        original=ROOT/m['scale_correction']['original_manifest'];old=pose_manifest(original)
        assert m['pose']==old['pose'] and m['export']['native']==old['export']['native']
        assert sha((path.parent/m['source']['file']).resolve())==old['source']['sha256']==m['source']['sha256']
        prior=next((p for p in registry['poses'] if p['original_manifest']==original.relative_to(ROOT).as_posix()),None)
        if prior:
            assert replace and prior['manifest']!=path.relative_to(ROOT).as_posix(), 'Preserve old revision in a separate package'
            registry.setdefault('superseded_revisions',[]).append(prior)
            registry['poses'].remove(prior)
        assert m['pose']['frame']==frame
        for a in m['assets']:
            assert (a['width'],a['height'])==(16,14) and sha(path.parent/a['file'])==a['sha256']
            assert (path.parent/a['file']).stat().st_size==16*14*a['density']**2*4
        items.append(dict(original_manifest=original.relative_to(ROOT).as_posix(),
            manifest=path.relative_to(ROOT).as_posix(),sheet=m['pose']['sheet'],frame=frame,
            source_sha256=m['source']['sha256'],assets=m['assets'],
            internal_visual='Inspected12x8xagainst same-direction walking scale',
            miguel='Reference pair scale approved' if approval else 'General scale criterion approved; individual final gameplay pending'))
    assert items[0]['sheet']==items[1]['sheet']
    registry['poses'].extend(items);registry['poses'].sort(key=lambda p:(p['sheet'],p['frame']))
    registry['counts']=dict(poses=len(registry['poses']),derivatives=sum(len(p['assets']) for p in registry['poses']))
    REGISTRY.write_text(json.dumps(registry,indent=2)+'\n')
    name=block.lower().replace('.','-')+'.json'
    evidence=dict(block=block,status='Master/native/density invariants PASS; internal scale inspection PASS; final gameplay pending',
        counts=registry['counts'],poses=items,review=(package/'review.png').relative_to(ROOT).as_posix(),next=next_task)
    (ROOT/'docs/modernization/evidence'/name).write_text(json.dumps(evidence,indent=2)+'\n')
    for filename in ('PLAN_TRABAJO.md','CONTINUIDAD.md'):
        path=ROOT/'docs/modernization'/filename;t=path.read_text(encoding='utf-8')
        marker='- **Siguiente tarea única:**' if filename=='PLAN_TRABAJO.md' else '- **Siguiente trabajo según el plan:**'
        t=re.sub(r'^'+re.escape(marker)+r'.*$',lambda _:marker+' '+next_task,t,count=1,flags=re.M)
        progress=f"- **Escala de natación — progreso:**{registry['counts']['poses']}/32poses y{registry['counts']['derivatives']}/64derivados preparados; último{block}. CriterioD2 aprobado por Miguel, escala respecto a marcha propia; maestros/contratos intactos, sin nuevo arte ni simulación. Corrección completa y prueba jugable aún pendientes. [Evidencia](evidence/{name})."
        if '- **Escala de natación — progreso:**' in t:
            t=re.sub(r'^- \*\*Escala de natación — progreso:\*\*.*$',lambda _:progress,t,count=1,flags=re.M)
        else:
            pos=t.index('\n',t.index('- **Escala de natación — prototipoE2'))+1;t=t[:pos]+progress+'\n'+t[pos:]
        path.write_text(t,encoding='utf-8')
    return registry['counts']


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--package',type=Path,required=True);p.add_argument('--block',required=True)
    p.add_argument('--next',required=True);p.add_argument('--approved-reference',action='store_true')
    p.add_argument('--replace',action='store_true')
    a=p.parse_args();print(json.dumps(finish(a.package.resolve(),a.block,a.next,a.approved_reference,a.replace)))
