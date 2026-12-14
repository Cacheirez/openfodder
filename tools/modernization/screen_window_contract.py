"""Pin the reviewed Window adapter and its unchanged predecessor.
The functional Window/Mouse suite tests the accepted implementation. These
hashes protect entire source files, not gameplay reference states.
GPL-3.0-or-later.
"""
import hashlib
CLASSIC = 'ba86d285726380e33855d5de583d9cae6f51ea9d7a2ca281e64c488e31ba1208'
INTEGRATED = 'fc1dd9e8aeaebdad881ff8b7dc9e9fe95e82ac5874432804b7e0c7e6ff0f6a29'

def verify_window_integration(current, original):
    digest=lambda s:hashlib.sha256(s.encode()).hexdigest()
    assert digest(original)==CLASSIC, "Unexpected classic Window baseline"
    current=current.replace('void cWindow::RenderAt( cSurface* pImage, bool pMission, const openfodder::MissionHDInput* pInput ) {',
        'void cWindow::RenderAt( cSurface* pImage, bool pMission ) {',1)
    current=current.replace('const int hd=pInput ? RenderSealedMissionHD(pImage,Src,Dest,*pInput) :\n        (pMission || frozenSoldiers) ? TryRenderMissionHD(pImage,Src,Dest) : -1;',
        'const int hd=(pMission || frozenSoldiers) ? TryRenderMissionHD(pImage,Src,Dest) : -1;',1)
    frozen='''    const bool frozenSoldiers=!pMission && openfodder::CF1PlayerCatalogEnabled() &&
        pImage==g_Fodder->mSurface && g_Fodder->mPhase_In_Progress &&
        g_Fodder->mPhase_Paused && !g_Fodder->mPhase_ShowMapOverview && !g_Fodder->mInterruptCallback;
    const int hd=(pMission || frozenSoldiers) ? TryRenderMissionHD(pImage,Src,Dest) : -1;'''
    current=current.replace(frozen,'    const int hd=pMission ? TryRenderMissionHD(pImage,Src,Dest) : -1;',1)
    current=current.replace('    const int hd=pMission ? TryRenderMissionHD(pImage,Src,Dest) : -1;\n    const bool drawn=hd<0 ? SDL_RenderTexture(mRenderer,pImage->GetTexture(),&Src,&Dest) : hd==1;', '    const bool drawn=SDL_RenderTexture(mRenderer,pImage->GetTexture(),&Src,&Dest);', 1)
    assert digest(current)==INTEGRATED, "Window adapter changed; review its real-method integration tests"
