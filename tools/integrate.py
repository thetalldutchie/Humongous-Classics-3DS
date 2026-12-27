"""Install the Collection changes on a clean ScummVM 2026.2.0 tree, idempotently."""
from pathlib import Path
import shutil
root = Path("deps/scummvm-2026.2.0")
base = root/'backends/platform/3ds'
original = Path('deps/upstream-files')
def edit(name,fn):
    dest = (root if '/' in name else base)/name
    save = original/dest.relative_to(root)
    if not save.exists():
        save.parent.mkdir(exist_ok=True,parents=True)
        shutil.copyfile(dest,save)
    new = fn(save.read_text())
    if new!=dest.read_text():dest.write_text(new)
def replace(name,*pairs):
    def apply(t):
        for a,b in pairs:
            assert a in t,(name,a)
            t=t.replace(a,b,1)
        return t
    edit(name,apply)
replace('module.mk',('main.o ', 'collection.o '+chr(92)+'\n\tmain.o '))
replace('main.cpp',('64 * 1024;', '384 * 1024;'),('gfxSetWide(systemModel != SYSTEM_MODEL_2DS);','gfxSetWide(false);\n\tgfxSet3D(systemModel != SYSTEM_MODEL_2DS && systemModel != 5);'))
edit('osystem.cpp',lambda t:t.replace('/3ds/scummvm/','/3ds/hecollection/').replace('scummvm.ini','collection.ini').replace('scummvm.log','collection.log').replace('_screen(kScreenBoth)','_screen(kScreenTop)').replace('if (_screen == kScreenTop) {','if (heActive) {\n\t\t\tGSPLCD_PowerOnBacklight(GSPLCD_SCREEN_BOTH);\n\t\t} else if (_screen == kScreenTop) {'))
replace('options.cpp', ('"3ds_screen", kScreenBoth','"3ds_screen", kScreenTop'))
replace('osystem.h',('void updateBacklight();','''void updateBacklight();
    // Only the HID thread polls the hardware. Collection input is read under eventMutex.
    bool heActive = false;
    bool heDepth = true;
    bool heHasAudio = false;
    u32 heDown = 0, heHeld = 0;
    touchPosition heTouch = {};
    void heCapture(bool take);
    u32 heInput(u32 &held, touchPosition &pt);
    void heBegin(bool top, bool right = false);
    void heDraw(Sprite &sprite, float x, float y, float scale = 1.f);
    void heDrawGame();
    void heCreate(Sprite &sprite, int w, int h);
    C3D_RenderTarget *_renderTargetRight = nullptr;'''))
replace('osystem-events.cpp', ('// Touch screen events','''{
            Common::StackLock guard(*eventMutex);
            if (osys->heActive) {
                osys->heDown |= keysPressed;
                osys->heHeld = held;
                if (held & KEY_TOUCH) hidTouchRead(&osys->heTouch);
                lastTouch = {0,0};
                lastCircle = {0,0};
                continue;
            }
        }
        // Touch screen events'''),('bool OSystem_3DS::pollEvent(Common::Event &event) {','''void OSystem_3DS::heCapture(bool take) {
    {
        Common::StackLock lock(*eventMutex);
        heActive = take;
        heDown = heHeld = 0;
        heTouch = {0,0};
        while (!_eventQueue.empty()) _eventQueue.pop();
    }
    updateBacklight();
}
u32 OSystem_3DS::heInput(u32 &held, touchPosition &pt) {
    Common::StackLock lock(*eventMutex);
    held = heHeld;
    pt = heTouch;
    u32 result = heDown;
    heDown = 0;
    return result;
}

bool OSystem_3DS::pollEvent(Common::Event &event) {'''))
def main(t):
    a=t.index("static bool launcherDialog() {")
    b=t.index('static Common::Error identifyGame',a)
    t=t[:a]+'''#include "backends/platform/3ds/collection.h"

static bool launcherDialog() {
    ConfMan.getDomain(Common::ConfigManager::kTransientDomain)->clear();
    return N3DS::heLaunch();
}

'''+t[b:]
    return t.replace('if (nullptr == ConfMan.getActiveDomain()) {\n\t\t\tlauncherDialog();','if (nullptr == ConfMan.getActiveDomain()) {\n\t\t\tlauncherDialog();')
edit('base/main.cpp',main)
def engine(t):
    a=t.index('void Engine::openMainMenuDialog() {')
    b=t.index('setGameToLoadSlot(-1);',a)
    c=t.index('// Load savegame after main menu execution',b)
    d=t.index('if (ttsMan != nullptr)',c)
    e=t.index('ttsMan->popState();',d)+len('ttsMan->popState();')-1
    return t[:a]+'''#include "backends/platform/3ds/collection.h"
void Engine::openMainMenuDialog() {
    setGameToLoadSlot(-1);
    {
        PauseToken token = pauseEngine();
        N3DS::hePause(*this);
    }
    '''+t[c:d]+t[e+1:]
edit('engines/engine.cpp',engine)
def graphics(t):
    t=t.replace('\t_renderTargetBottom =','''    if (gfxIs3D()) {
        _renderTargetRight = C3D_RenderTargetCreate(240,400,GPU_RB_RGB8,-1);
        if (_renderTargetRight)
            C3D_RenderTargetSetOutput(_renderTargetRight,GFX_TOP,GFX_RIGHT,DISPLAY_TRANSFER_FLAGS);
        else gfxSet3D(false);
    }
    _renderTargetBottom =''',1)
    t=t.replace('C3D_RenderTargetDelete(_renderTargetTop);','if (_renderTargetRight) C3D_RenderTargetDelete(_renderTargetRight);\n\tC3D_RenderTargetDelete(_renderTargetTop);')
    a=t.index('// Render top screen')
    b=t.index('// Render bottom screen',a)
    block=t[a:b]
    # Retain ScummVM's unmodified orthographic transform and cursor. Only
    # the launcher submits a GFX_RIGHT target. A game is always one flat pass.
    t=t[:a]+"heDrawGame();\n\n\t\t"+t[b:]
    funcs='''
void OSystem_3DS::heCreate(Sprite &s, int w, int h) {
    s.create(w,h,&_modeRGBA8);
    s.setFilteringMode(true);
}
void OSystem_3DS::heDraw(Sprite &s, float x, float y, float scale) {
    C3D_Mtx m;
    Mtx_Identity(&m);
    m.r[0].x = m.r[1].y = scale;
    m.r[0].w = x;
    m.r[1].w = y;
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,_modelviewLocation,&m);
    s.render();
}
void OSystem_3DS::heBegin(bool top, bool right) {
    C3D_RenderTarget *rt = top ? (right ? _renderTargetRight : _renderTargetTop) : _renderTargetBottom;
    C3D_RenderTargetClear(rt, C3D_CLEAR_ALL, 0x00000000, 0);
    C3D_FrameDrawOn(rt);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,_projectionLocation,top ? &_projectionTop : &_projectionBottom);
}
void OSystem_3DS::heDrawGame() {
    '''+block+'''
}
'''
    return t.replace('void OSystem_3DS::updateScreen() {',funcs+'\nvoid OSystem_3DS::updateScreen() {')
edit('osystem-graphics.cpp',graphics)
for f in Path("native").glob('*'):
    if f.suffix not in ['.h','.cpp','.inc']:continue
    dest=base/f.name
    if not dest.is_file() or dest.read_bytes()!=f.read_bytes():shutil.copyfile(f,dest)
# The custom hub is a launcher, like the standard LauncherDialog. Mark it as such.
replace('sprite.cpp',(': textureTransferFlags(0)',': texture{}, textureTransferFlags(0)'))
replace('osystem-audio.cpp',
('const int channel = 0;', '''// Some users have not dumped their console's DSP firmware yet. Keep
    // audio-driven game logic alive on those systems without queuing DSP buffers.
    if (!hasAudio) {
        int16 silence[512 * 2];
        const u64 step = 512ULL * SYSCLOCK_ARM11 / mixer->getOutputRate();
        u64 next = svcGetSystemTick();
        while (!osys->exiting) {
            if (!osys->sleeping) mixer->mixCallback(reinterpret_cast<byte *>(silence), sizeof(silence));
            next += step;
            u64 now = svcGetSystemTick();
            if (next > now) svcSleepThread((next - now) * 1000000000ULL / SYSCLOCK_ARM11);
            else { next = now; svcSleepThread(1000000); }
        }
        return;
    }
    const int channel = 0;'''),
('''_mixer->setReady(false);

	if (hasAudio) {''','''_mixer->setReady(true);
    heHasAudio=hasAudio;
    {'''),
('''if (hasAudio) {
		threadJoin(audioThread, U64_MAX);
		threadFree(audioThread);
		ndspExit();
	}''','''if (audioThread) {
        threadJoin(audioThread, U64_MAX);
        threadFree(audioThread);
    }
    if (hasAudio) ndspExit();'''))
# Keep stock access to the games and engine, but route text input through the touch screen.
def bind_keyboard(t):
    t = '#include "backends/platform/3ds/collection.h"\n' + t
    a = t.index('case Common::EVENT_VIRTUAL_KEYBOARD:')
    b = t.index('case Common::EVENT_RETURN_TO_LAUNCHER:',a)
    t=t[:a]+'''case Common::EVENT_VIRTUAL_KEYBOARD:
        if (g_engine && !g_engine->isPaused()) {
            PauseToken token=g_engine->pauseEngine();
            N3DS::heKeyboard();
        }
        forwardEvent=false;
        break;
    '''+t[b:]
    a=t.index('#ifdef ENABLE_VKEYBD',t.index('void DefaultEventManager::init()'))
    b=t.index('#endif',a)+len('#endif')
    return t[:a]+t[b:]
edit('backends/events/default/default-events.cpp',bind_keyboard)
def post(path,fn):
    dest=base/path
    old=dest.read_text()
    new=fn(old)
    if new!=old:dest.write_text(new)
post('main.cpp',lambda t:'\n'.join(line for line in t.split('\n') if 'gdbHioDev' not in line))
post('osystem-graphics.cpp',lambda t:'\n'.join(line for line in t.split('\n') if 'debug("' not in line))
post('osystem-events.cpp',lambda t:t.replace('Common::StackLock lock(*eventMutex);\n\n\tif (_eventQueue.empty()) {','''if (heNextKey(event)) return true;
    Common::StackLock lock(*eventMutex);

    if (_eventQueue.empty()) {''').replace('#include "gui/gui-manager.h"','#include "gui/gui-manager.h"\n#include "backends/platform/3ds/collection.h"')
    .replace('inputMode = savedInputMode = MODE_HOVER;', 'inputMode = savedInputMode = MODE_HOVER;\n            ConfMan.setBool("he_drag",false,Common::ConfigManager::kApplicationDomain);')
    .replace('inputMode = savedInputMode = MODE_DRAG;', 'inputMode = savedInputMode = MODE_DRAG;\n                ConfMan.setBool("he_drag",true,Common::ConfigManager::kApplicationDomain);')
    .replace('heActive = take;', '''if (!take) {
            savedInputMode = ConfMan.getBool("he_drag") ? MODE_DRAG : MODE_HOVER;
            if (_magnifyMode == MODE_MAGOFF) inputMode = savedInputMode;
        }
        heActive = take;''')
    .replace('void OSystem_3DS::heCapture(bool take)', 'void OSystem_3DS::heCapture(bool take)'))
# Refresh stock audio only while buffers are valid.
post('osystem-audio.cpp',lambda t:t.replace('32 * 1048','48 * 1024').replace('for (int i = 0; i < bufferCount; ++i)\n\t\tlinearFree', 'ndspChnWaveBufClear(channel);\n\tfor (int i = 0; i < bufferCount; ++i)\n\t\tlinearFree'))
post('options.cpp',lambda t:t.replace('_screen = (Screen)ConfMan.getInt("3ds_screen");','''_screen = (Screen)ConfMan.getInt("3ds_screen");
    if (_screen < kScreenTop || _screen > kScreenBoth) _screen = kScreenTop;
    if (_screen != kScreenBoth) _magnifyMode = MODE_MAGOFF;'''))
post('osystem-events.cpp',lambda t:t.replace('#include "gui/gui-manager.h"','#include "gui/gui-manager.h"\n#include "common/config-manager.h"'))
# Keep upstream copyright, SDK headers and the hardware memory mode definition.
# Our split is a standalone include so the same allocator can be tested on host.
def heaps(t):
    return t[:t.index('#define HEAP_SPLIT_SIZE_CAP')] + t[t.index('#define APPMEMTYPE'):t.index('extern "C" void __system_allocateHeaps')] + '#include "he_memory.inc"\n'
edit('allocHeapsOverride.cpp',heaps)
