"""Emit canonical WindowHD with private one-shot SDL failure injection for SCR60.4.
Never writes Source or weakens production controls. Build with the same SDK/config.
"""
import argparse
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
HOOK='static bool Scr60TestFail(const char* point){\n    const char* option=std::getenv("SCR60_TEST_FAULT");static bool fired=false;\n    if(option && !fired && std::strcmp(option,point)==0){fired=true;std::fprintf(stderr,"SCR60_FAULT: %s\\n",point);return true;}return false;\n}\nstatic SDL_Texture* Scr60TestTexture(SDL_Renderer*r,SDL_PixelFormat f,SDL_TextureAccess a,int w,int h){return Scr60TestFail("texture")?nullptr:SDL_CreateTexture(r,f,a,w,h);}\nstatic bool Scr60TestUpload(SDL_Texture*t,const SDL_Rect*r,const void*p,int pitch){return !Scr60TestFail("upload")&&SDL_UpdateTexture(t,r,p,pitch);}\nstatic bool Scr60TestDraw(SDL_Renderer*r,SDL_Texture*t,const SDL_FRect*s,const SDL_FRect*d){return !Scr60TestFail("draw")&&SDL_RenderTexture(r,t,s,d);}\n#define SDL_CreateTexture Scr60TestTexture\n#define SDL_UpdateTexture Scr60TestUpload\n#define SDL_RenderTexture Scr60TestDraw\n#include "Utils/MissionVisualSDL.hpp"\n#undef SDL_CreateTexture\n#undef SDL_UpdateTexture\n#undef SDL_RenderTexture'
def emit(path):
    path=path.resolve()
    if path.exists() or path.is_relative_to(ROOT/'Source'):raise ValueError('preserve Source and old observers')
    source=(ROOT/'Source/WindowHD.cpp').read_text(encoding='utf-8')
    marker='#include "Utils/MissionVisualSDL.hpp"';assert source.count(marker)==1
    path.write_bytes(source.replace(marker,HOOK).encode())
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--emit',type=Path,required=True);emit(p.parse_args().emit)
