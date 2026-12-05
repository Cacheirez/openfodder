"""Create a distinct review launcher for the qualified existing swimming correction."""
import argparse
import json
import shutil
from pathlib import Path
from prepare_enemy_blue import ROOT,sha


def load(p):return json.loads(p.read_text(encoding='utf-8'))


def prepare(workspace):
    out=workspace/'swim-scale-review-v1';script=workspace/'Probar-P1-EnemigosAzulesNado.ps1';cmd=workspace/'PROBAR_ENEMIGOS_AZULES_NADO_P1.cmd'
    assert not any(p.exists() for p in (out,script,cmd)), 'Preserve every old review/launcher'
    blue=load(workspace/'enemy-blue-review-v1/review-evidence.json')
    old=load(ROOT/'docs/modernization/evidence/enemy-review-p1-ready-v1.json')
    frozen={Path(p):h for p,h in old['previous_launchers'].items()}
    for name in ('PROBAR_ENEMIGOS_P1.cmd','Probar-P1-Enemigos.ps1'):frozen[workspace/name]=old['files'][name]
    frozen[workspace/'PROBAR_ENEMIGOS_AZULES_P1.cmd']=blue['launcher_sha256']
    frozen[workspace/'Probar-P1-EnemigosAzules.ps1']=blue['script_sha256']
    assert all(sha(p)==h for p,h in frozen.items())
    candidate=workspace/'swim-scale-complete-technical-v1/12x';m=load(candidate/'candidate-manifest.json')
    assert len(m['assets'])==473 and all(sha(candidate/a['file'])==a['sha256'] for a in m['assets'])
    previous=workspace/'enemy-blue-review-v1'
    assert sha(previous/'native_probe.exe')==blue['executable_sha256'] and sha(previous/'SDL3.dll')==blue['sdl_sha256']
    text=(workspace/'Probar-P1-EnemigosAzules.ps1').read_text(encoding='utf-8')
    assert text.count(blue['manifest_sha256'].upper())==1
    text=text.replace(blue['manifest_sha256'].upper(),sha(candidate/'candidate-manifest.json').upper())
    text=text.replace('enemy-blue-review-v1/','swim-scale-review-v1/')
    text=text.replace('OpenFodder-P1-EnemigosAzules-','OpenFodder-P1-EnemigosAzulesNado-')
    text=text.replace('enemigos-azules-snapshots-','enemigos-azules-nado-snapshots-')
    command=(workspace/'PROBAR_ENEMIGOS_AZULES_P1.cmd').read_text().replace('Probar-P1-EnemigosAzules.ps1',script.name)
    out.mkdir();shutil.copytree(candidate,out/'candidate')
    for name in ('native_probe.exe','SDL3.dll'):shutil.copyfile(previous/name,out/name)
    script.write_text(text,encoding='utf-8');cmd.write_text(command)
    assert all(sha(p)==h for p,h in frozen.items())
    result=dict(schema=1,status='Integrity PASS; actual CMD check and Miguel gameplay review pending',
        directory=str(out),launcher=str(cmd),frozen_previous_launcher_files=len(frozen),
        manifest_sha256=sha(out/'candidate/candidate-manifest.json'),executable_sha256=sha(out/'native_probe.exe'),
        sdl_sha256=sha(out/'SDL3.dll'),script_sha256=sha(script),launcher_sha256=sha(cmd),
        runtime='Same existing Sourcea192 executable; no new compilation or simulation change')
    (out/'review-evidence.json').write_text(json.dumps(result,indent=2)+'\n')
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--workspace',type=Path,required=True)
    print(json.dumps(prepare(p.parse_args().workspace)))
