"""Build a canonical CD32 review executable with an existing qualified SDK/project.
No observer hooks, data download, tool installation or Source changes.
"""
import argparse, json, os, shutil, subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def run(a):
    out=a.out.resolve();base=a.base_build.resolve()
    if os.name!='nt' or out.exists():raise ValueError('Windows only; preserve existing outputs')
    subprocess.run(['git','diff','--quiet','HEAD','--','Source'],cwd=ROOT,check=True)
    cache={}
    for line in (base/'CMakeCache.txt').read_text(encoding='utf-8').splitlines():
        if '=' in line and ':' in line and not line.startswith(('#','//')):
            k,v=line.split('=',1);cache[k.split(':')[0]]=v
    project=Path(cache['CMAKE_HOME_DIRECTORY']);text=(project/'CMakeLists.txt').read_text(encoding='utf-8')
    old=(project/'WindowHD.cpp').as_posix();assert text.count(old)==1
    text=text.replace(old,(ROOT/'Source/WindowHD.cpp').as_posix())
    audio=(project/'Sound_Amiga.audio-observer.cpp').as_posix()
    if audio in text:text=text.replace(audio,(ROOT/'Source/Amiga/Sound_Amiga.cpp').as_posix())
    out.mkdir(parents=True);(out/'project').mkdir();(out/'project/CMakeLists.txt').write_bytes(text.encode())
    with (out/'build.log').open('w') as log:
        subprocess.run([cache['CMAKE_COMMAND'],'-S',str(out/'project'),'-B',str(out/'build'),'-DSDL3_DIR='+cache['SDL3_DIR']],check=True,stdout=log,stderr=subprocess.STDOUT)
        subprocess.run([cache['CMAKE_COMMAND'],'--build',str(out/'build'),'--config','Release','--parallel','2'],check=True,stdout=log,stderr=subprocess.STDOUT)
    exe=out/'build/Release/native_probe.exe';shutil.copy2(Path(cache['SDL3_DIR']).parent/'lib/x64/SDL3.dll',exe.parent/'SDL3.dll')
    (out/'provenance.json').write_text(json.dumps(dict(source_tree=subprocess.check_output(['git','rev-parse','HEAD:Source'],cwd=ROOT,text=True).strip(),observer_hooks=False,native_amiga_sdl_audio=True,pc_mixer=False,scope='CD32 only; canonical Source, same persistent SDL and compile definitions as qualified private controls'),indent=2)+'\n')
    print('PASS canonical private review build; qualification and CI gate remain separate')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--base-build',type=Path,required=True);p.add_argument('--out',type=Path,required=True);run(p.parse_args())
