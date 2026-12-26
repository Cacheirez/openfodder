"""Stage a new private SCR60 review; preserve v1, assets, saves and launchers.

Qualification/preflight/CI remain separate gates. Never marks a staged copy
ready, installs launchers or downloads tools. All commercial inputs stay private.
"""
import argparse,hashlib,json,shutil,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def prepare(a):
    old,out,canonical,probe=(p.resolve() for p in (a.previous,a.out,a.canonical,a.probe))
    if out.exists() or out.parent!=old.parent or out==old:raise ValueError('New sibling directory required')
    meta=json.loads((old/'prepared-review.json').read_text(encoding='utf-8-sig'))
    source=subprocess.check_output(['git','rev-parse','HEAD:Source'],cwd=ROOT,text=True).strip()
    canmeta=json.loads((canonical/'provenance.json').read_text())
    diagmeta=json.loads((probe/'provenance.json').read_text())
    if canmeta['source_tree']!=source or diagmeta['source_tree']!=source:raise ValueError('Source identity differs')
    if canmeta['observer_hooks'] or not diagmeta['observer_hooks']:raise ValueError('Build roles differ')
    exe=canonical/'build/Release/native_probe.exe';diag=probe/'build/Release/native_probe.exe'
    sdl=exe.parent/'SDL3.dll'
    if sha(sdl)!=meta['sdl_sha256'] or sha(diag.parent/'SDL3.dll')!=meta['sdl_sha256']:raise ValueError('SDL identity differs')
    if sha(diag)!=diagmeta['executable_sha256']:raise ValueError('Observer changed')
    out.mkdir()
    for folder in ('candidate','data'):shutil.copytree(old/folder,out/folder)
    for name in ('private-data-hashes.json','empty-input.txt'):shutil.copy2(old/name,out/name)
    (out/'bin').mkdir();shutil.copy2(exe,out/'bin/native_probe.exe');shutil.copy2(diag,out/'bin/scroll_probe.exe');shutil.copy2(sdl,out/'bin/SDL3.dll')
    prior=meta
    meta={k:prior[k] for k in ('schema','scope','campaign_sha256','sdl_sha256','densities')}
    meta.update(qualified=False,technical_qualified=False,launch_ready=False,
        candidate_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
        source_tree=source,executable_sha256=sha(exe),prior_executable_sha256=prior['executable_sha256'],
        status='Staged right-hold correction and private interactive observer; current CI/preflight pending; Miguel acceptance pending',
        ci_commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip(),
        visual_review='REOPENED: Miguel reports stutter and lost right autofire; no new acceptance',
        audio_review='PENDING_MIGUEL',preflight_results={},launcher_preflight='PENDING',
        next='Current CI, preflight, then bounded interactive M2P1 review with Miguel',
        ci_runs=[],preflight={},scroll_probe=dict(technical_qualified=False,executable_sha256=sha(diag),
            provenance=diagmeta,buffer_limit_bytes=8*1024*1024,automatic_input=False,automatic_exit=False))
    (out/'prepared-review.json').write_text(json.dumps(meta,indent=2)+'\n')
    (out/'canonical-provenance.json').write_text(json.dumps(canmeta,indent=2)+'\n')
    print('Private review staged, launch gates remain closed; previous copy unchanged.')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for k in ('previous','canonical','probe','out'):p.add_argument('--'+k,type=Path,required=True)
    prepare(p.parse_args())
