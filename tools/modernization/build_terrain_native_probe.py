"""Diagnostic-only WindowHD copy: first retained terrain in a stable palette."""
import argparse
from pathlib import Path
from build_walk_native_probe import project

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--project',type=Path,required=True)
    p.add_argument('--headers',type=Path,required=True)
    a=p.parse_args();project(a.project.resolve(),a.headers.resolve())
    path=a.project/'WindowHD.cpp';text=path.read_text(encoding='utf-8')
    needle='if(!nonBlack)return classic("black-palette");'
    assert text.count(needle)==1
    text='#include "terrain_native_probe.hpp"\n'+text.replace(needle,needle+'\n        if(!paletteTransition)openfodder::ExportTerrainNativeSnapshot(scene);')
    path.write_text(text,encoding='utf-8')
    cmake=a.project/'CMakeLists.txt'
    root=Path(__file__).resolve().parents[2]
    with cmake.open('a',encoding='utf-8') as out:
        out.write('\nadd_executable(terrain_check "'+(root/'tools/modernization/check_terrain_native_snapshot.cpp').as_posix()+'")\n')
        out.write('target_include_directories(terrain_check PRIVATE "'+(root/'Source').as_posix()+'" "'+a.headers.resolve().as_posix()+'")\n')
        out.write('add_executable(terrain_export "'+(root/'tools/modernization/export_terrain_sample.cpp').as_posix()+'")\n')
        out.write('target_include_directories(terrain_export PRIVATE "'+(root/'Source').as_posix()+'" "'+a.headers.resolve().as_posix()+'")\n')
    print('Prepared diagnostic-only terrain copy; engine Source unchanged')
