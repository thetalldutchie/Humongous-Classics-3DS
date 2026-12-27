/* HE Collection, native 3DS front end for ScummVM. GPL-3.0-or-later. */
#pragma once
class Engine;
namespace N3DS {
bool heLaunch();
void hePause(Engine &engine);
}
namespace Common { struct Event; }
namespace N3DS {
void heKeyboard();
bool heNextKey(Common::Event &event);
}
