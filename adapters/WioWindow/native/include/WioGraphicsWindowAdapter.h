#pragma once
#include "WioGraphicsNative.h"
#include "WioWindowNative.h"

namespace WioGraphics::WindowAdapter {
    inline const char domain = 0;

    inline bool Alive(Native::Id id) {
        return WioWindow::Native::IsAlive(id);
    }

    inline bool Current(Native::Id id) {
        Native::Id current = 0;
        return WioWindow::Native::GetCurrentContextWindowId(current) == 0 && current == id;
    }

    inline Native::Proc Resolve(Native::Id id, const char* name) {
        GLFWglproc procedure = nullptr;
        return WioWindow::Native::ResolveOpenGLProc(id, name, procedure) == 0 ? reinterpret_cast<Native::Proc>(procedure) : nullptr;
    }

    inline Native::Code Register(Native::Id id, Native::Id& token) {
        return Native::RegisterContext({&domain, id, Alive, Current, Resolve}, token);
    }
}
