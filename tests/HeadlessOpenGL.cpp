// Linux/Mesa integration test. Real OpenGL driver; independent EGL provider.
// No EGL SDK headers required; EGL symbols resolved from libEGL.so.1.
#include "WioGraphicsNative.h"
#include <dlfcn.h>
#include <cassert>
#include <iostream>
#include <array>
#include <cstdlib>
using namespace WioGraphics::Native;
using EGLDisplay = void*;
using EGLConfig = void*;
using EGLContext = void*;
using EGLSurface = void*;
using EGLint = int;
using EGLBoolean = unsigned int;
using EGLenum = unsigned int;
static void* lib = nullptr;
static Proc(*getProc)(const char*) = nullptr;
template<class T> T sym(const char* name) {
    return reinterpret_cast<T>(dlsym(lib, name));
}

static const char domain = 0;
static EGLContext liveContext = nullptr;
static EGLContext(*getCurrent)() = nullptr;
static bool Alive(Id id) {
    return id == 1 && liveContext != nullptr;
}

static bool CurrentContext(Id id) {
    return Alive(id) && getCurrent() == liveContext;
}

static Proc Resolve(Id id, const char* name) {
    return CurrentContext(id)?getProc(name):nullptr;
}

static void ok(Code c) {
    if (c) {
        std::cerr<<c<<": "<<LastMessage()<<'\n';
        std::abort();
    }
}
int main() {
    lib = dlopen("libEGL.so.1", RTLD_NOW|RTLD_LOCAL);
    if (!lib) {
        std::cerr<<"EGL unavailable\n";
        return 77;
    }
    getProc = sym<Proc(*)(const char*)>("eglGetProcAddress");
    getCurrent = sym<EGLContext(*)()>("eglGetCurrentContext");
    assert(getProc && getCurrent);
    auto getDisplay = reinterpret_cast<EGLDisplay(*)(EGLenum, void*, const EGLint*)>(getProc("eglGetPlatformDisplayEXT"));
    auto initialize = sym<EGLBoolean(*)(EGLDisplay, EGLint*, EGLint*)>("eglInitialize");
    auto bind = sym<EGLBoolean(*)(EGLenum)>("eglBindAPI");
    auto choose = sym<EGLBoolean(*)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*)>("eglChooseConfig");
    auto surface = sym<EGLSurface(*)(EGLDisplay, EGLConfig, const EGLint*)>("eglCreatePbufferSurface");
    auto context = sym<EGLContext(*)(EGLDisplay, EGLConfig, EGLContext, const EGLint*)>("eglCreateContext");
    auto makeCurrent = sym<EGLBoolean(*)(EGLDisplay, EGLSurface, EGLSurface, EGLContext)>("eglMakeCurrent");
    auto destroyContext = sym<EGLBoolean(*)(EGLDisplay, EGLContext)>("eglDestroyContext");
    auto destroySurface = sym<EGLBoolean(*)(EGLDisplay, EGLSurface)>("eglDestroySurface");
    auto terminate = sym<EGLBoolean(*)(EGLDisplay)>("eglTerminate");
    if (!getDisplay || !initialize || !bind || !choose || !surface || !context || !makeCurrent || !destroyContext || !destroySurface || !terminate) return 77;
    EGLDisplay d = getDisplay(0x31DD, nullptr, nullptr);
    if (!d || !initialize(d, nullptr, nullptr)) return 77;
    if (!bind(0x30A2)) {
        terminate(d);
        return 77;
    } // EGL_OPENGL_API
    constexpr EGLint none = 0x3038;
    const EGLint cfg[] = {0x3033, 1, 0x3040, 8, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8, none};
    EGLConfig c = nullptr;
    EGLint n = 0;
    if (!choose(d, cfg, &c, 1, &n) || !n) {
        terminate(d);
        return 77;
    }
    const EGLint dims[] = {0x3057, 64, 0x3056, 64, none};
    const EGLint attrs[] = {0x3098, 3, 0x30FB, 3, 0x30FD, 1, none};
    EGLSurface s = surface(d, c, dims);
    EGLContext ctx = context(d, c, nullptr, attrs);
    if (!s || !ctx || !makeCurrent(d, s, s, ctx)) {
        if (ctx) {
            destroyContext(d, ctx);
        }
        if (s) {
            destroySurface(d, s);
        }
        terminate(d);
        return 77;
    }
    liveContext = ctx;
    Id device = 0, program = 0, mesh = 0, token = 0;
    ok(RegisterContext({&domain, 1, Alive, CurrentContext, Resolve}, token));
    ok(Attach(token, device));
    ReleaseContext(token);
    I major, minor;
    ok(GetVersion(device, major, minor));
    ok(SetViewport(device, 0, 0, 64, 64));
    ok(Clear(device, 0, 0, 0, 1, 1));
    const std::string vs = "#version 330 core\nlayout(location=0) in vec2 position;\nvoid main(){ gl_Position=vec4(position,0.0,1.0); }";
    const std::string fs = "#version 330 core\nout vec4 color;\nuniform vec4 tint;\nvoid main(){ color=tint; }";
    ok(CreateProgram(device, vs, fs, program));
    // (-0.6,-0.5), (0.6,-0.5), (0,0.65), packed IEEE float32 LE.
    ok(CreateMeshHex(device, "9a9919bf000000bf9a99193f000000bf000000006666263f", 8, mesh));
    ok(SetAttribute(device, mesh, 0, 2, 0));
    ok(SetUniformVec4(device, program, "tint", 1, 0, 0, 1));
    ok(Draw(device, program, mesh, 3, 0, 3));
    auto read = reinterpret_cast<void(*)(int, int, int, int, U, U, void*)>(getProc("glReadPixels"));
    assert(read);
    std::array<unsigned char, 4> center{}, corner{};
    read(32, 32, 1, 1, 0x1908, 0x1401, center.data());
    read(0, 0, 1, 1, 0x1908, 0x1401, corner.data());
    assert(center[0]>240 && center[1]<10 && center[2]<10 && corner[0]<10 && corner[1]<10 && corner[2]<10);
    ok(CloseMesh(device, mesh));
    ok(CloseProgram(device, program));
    ok(CloseDevice(device));
    assert(makeCurrent(d, nullptr, nullptr, nullptr));
    liveContext = nullptr;
    destroyContext(d, ctx);
    destroySurface(d, s);
    terminate(d);
    dlclose(lib);
    std::cout<<"Real OpenGL "<<major<<'.'<<minor<<" headless triangle pixel check: PASS\n";
}
