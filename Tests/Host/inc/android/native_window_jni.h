#pragma once
struct ANativeWindow{int w,h;};
inline int ANativeWindow_getWidth(ANativeWindow*w){return w->w;}inline int ANativeWindow_getHeight(ANativeWindow*w){return w->h;}inline void ANativeWindow_release(ANativeWindow*){}
