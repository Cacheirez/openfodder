"""Extend an existing private scene probe, without modifying production Source.

Keep its original binary before rebuilding. Snapshot bytes and map identity stay
private. This hook records the same first retained scene as the terrain exporter.
"""
import argparse
from pathlib import Path


def extend(project):
    path = project/'WindowHD.cpp'
    text = path.read_text()
    hook = '        if(!paletteTransition)openfodder::ExportSceneNativeCensus(scene,current.indexed.colors);'
    assert text.count(hook) == 1 and 'ExportTerrainNativeSnapshot' not in text
    text = '#include "terrain_native_probe.hpp"\n' + text
    extra = '''
        static bool terrainContextCaptured=false;
        const char* terrainOut=std::getenv("OPENFODDER_TERRAIN_NATIVE_OUT");
        if(!paletteTransition && terrainOut && *terrainOut && !terrainContextCaptured){
            nlohmann::json context={
                {"map_offset_bytes",g_Fodder->mMapTile_Ptr},
                {"map_width",g_Fodder->mMapLoaded->getWidth()},
                {"row_offset",g_Fodder->mMapTile_RowOffset},
                {"column_offset",g_Fodder->mMapTile_ColumnOffset},
                {"camera_x_fixed",g_Fodder->mCameraX},
                {"camera_y_fixed",g_Fodder->mCameraY},
                {"map_bytes",g_Fodder->mMap->size()},
                {"map_sha256",openfodder::SoldierSHA256(*g_Fodder->mMap)}};
            openfodder::ExportTerrainNativeSnapshot(scene,context);
            terrainContextCaptured=true;
        }
'''
    path.write_text(text.replace(hook,hook+extra),newline='\n')
    print('Extended private scene probe with one bounded CD32 terrain snapshot')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project',type=Path,required=True)
    extend(parser.parse_args().project)
