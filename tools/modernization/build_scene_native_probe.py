"""Generate private all-command census before resolver early rejection; engine unchanged."""
import argparse
from pathlib import Path
from build_walk_native_probe import project

if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--project', type=Path, required=True)
    p.add_argument('--headers', type=Path, required=True)
    a=p.parse_args();project(a.project.resolve(),a.headers.resolve())
    path=a.project/'WindowHD.cpp';source=path.read_text()
    needle='if(!nonBlack)return reject("black-palette");'
    assert source.count(needle)==1
    source='#include "scene_native_probe.hpp"\n'+source.replace(needle,
        needle+'\n        if(!input.paletteTransition)openfodder::ExportSceneNativeCensus(scene,current.indexed.colors);')
    path.write_text(source)
