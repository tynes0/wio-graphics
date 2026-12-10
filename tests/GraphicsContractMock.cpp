#include "WioGraphicsNative.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <string_view>
#include <unordered_set>
#include <thread>
using namespace WioGraphics::Native;
namespace Mock {
    U next = 1, error = 0, boundProgram = 0, boundVao = 0, boundBuffer = 0, clearMask = 0;
    I major = 3, minor = 3, profile = 1, draws = 0, bytes = 0;
    bool compileOk = true, linkOk = true;
    std::string missing;
    std::unordered_set<U> shaders, programs, vaos, buffers;
    U GetError() {
        U e = error;
        error = 0;
        return e;
    }

    void GetIntegerv(U k, I* p) {
        *p = k == GL_MAJOR_VERSION?major:k == GL_MINOR_VERSION?minor:k == GL_CONTEXT_PROFILE_MASK?profile:16;
    }

    void Viewport(I, I, I, I) {
    }

    void ClearColor(float, float, float, float) {
    }

    void Clear(U mask) {
        clearMask = mask;
    }

    void Enable(U) {
    }

    void Disable(U) {
    }

    void BlendFunc(U, U) {
    }

    void Scissor(I, I, I, I) {
    }

    U CreateShader(U) {
        auto n = next++;
        shaders.insert(n);
        return n;
    }

    void ShaderSource(U, I, const char* const*, const I*) {
    }

    void CompileShader(U) {
    }

    void GetShaderiv(U id, U k, I* p) {
        assert(shaders.count(id));
        *p = k == GL_INFO_LOG_LENGTH?16:compileOk;
    }

    void GetShaderInfoLog(U, I n, I* written, char* p) {
        std::string_view s = "compile failed";
        assert(n>static_cast<I>(s.size()));
        std::memcpy(p, s.data(), s.size());
        *written = static_cast<I>(s.size());
    }

    void DeleteShader(U id) {
        assert(shaders.erase(id) == 1);
    }

    U CreateProgram() {
        auto n = next++;
        programs.insert(n);
        return n;
    }

    void AttachShader(U p, U s) {
        assert(programs.count(p) && shaders.count(s));
    }

    void LinkProgram(U) {
    }

    void GetProgramiv(U id, U k, I* p) {
        assert(programs.count(id));
        *p = k == GL_INFO_LOG_LENGTH?16:linkOk;
    }

    void GetProgramInfoLog(U, I n, I* w, char* p) {
        GetShaderInfoLog(0, n, w, p);
    }

    void DeleteProgram(U id) {
        assert(programs.erase(id) == 1);
    }

    void UseProgram(U p) {
        assert(!p || programs.count(p));
        boundProgram = p;
    }

    I GetUniformLocation(U p, const char* name) {
        assert(programs.count(p));
        return std::string_view(name) == "missing"?-1:0;
    }

    void Uniform1f(I, float) {
        assert(boundProgram);
    }

    void Uniform4f(I, float, float, float, float) {
        assert(boundProgram);
    }

    void GenVertexArrays(I n, U* p) {
        while (n--) {
            *p = next++;
            vaos.insert(*p++);
        }
    }

    void DeleteVertexArrays(I n, const U* p) {
        while (n--) {
            assert(vaos.erase(*p++) == 1);
        }
    }

    void BindVertexArray(U p) {
        assert(!p || vaos.count(p));
        boundVao = p;
    }

    void GenBuffers(I n, U* p) {
        while (n--) {
            *p = next++;
            buffers.insert(*p++);
        }
    }

    void DeleteBuffers(I n, const U* p) {
        while (n--) {
            assert(buffers.erase(*p++) == 1);
        }
    }

    void BindBuffer(U, U p) {
        assert(!p || buffers.count(p));
        boundBuffer = p;
    }

    void BufferData(U, Size size, const void*, U) {
        assert(boundBuffer);
        bytes = static_cast<I>(size);
    }

    void EnableVertexAttribArray(U) {
        assert(boundVao);
    }

    void VertexAttribPointer(U, I, U, unsigned char, I, const void*) {
        assert(boundVao && boundBuffer);
    }

    void DrawArrays(U, I, I) {
        assert(boundVao && boundProgram);
        ++draws;
    }
}

static const char domain = 0;
static Id current = 1;
static std::unordered_set<Id> alive{1, 2};
static bool Alive(Id id) {
    return alive.count(id) != 0;
}

static bool CurrentContext(Id id) {
    return current == id && Alive(id);
}

static Proc Resolve(Id id, const char* raw) {
    const std::string_view name = raw;
    if (id != current || name == Mock::missing) return nullptr;
#define MAP(n) \
    if (name == "gl" #n) return reinterpret_cast<Proc>(&Mock::n);
    MAP(GetError)
    MAP(GetIntegerv)
    MAP(Viewport)
    MAP(ClearColor)
    MAP(Clear)
    MAP(Enable)
    MAP(Disable)
    MAP(BlendFunc)
    MAP(Scissor)
    MAP(CreateShader)
    MAP(ShaderSource)
    MAP(CompileShader)
    MAP(GetShaderiv)
    MAP(GetShaderInfoLog)
    MAP(DeleteShader)
    MAP(CreateProgram)
    MAP(AttachShader)
    MAP(LinkProgram)
    MAP(GetProgramiv)
    MAP(GetProgramInfoLog)
    MAP(DeleteProgram)
    MAP(UseProgram)
    MAP(GetUniformLocation)
    MAP(Uniform1f)
    MAP(Uniform4f)
    MAP(GenVertexArrays)
    MAP(DeleteVertexArrays)
    MAP(BindVertexArray)
    MAP(GenBuffers)
    MAP(DeleteBuffers)
    MAP(BindBuffer)
    MAP(BufferData)
    MAP(EnableVertexAttribArray)
    MAP(VertexAttribPointer)
    MAP(DrawArrays)
#undef MAP
    return nullptr;
}

static ContextProvider Provider(Id id) {
    return {&domain, id, Alive, CurrentContext, Resolve};
}

static Code AttachMock(Id id, Id& out) {
    return AttachProvider(Provider(id), out);
}
int main() {
    Id device = 99, p = 99, m = 99, other = 0;
    Id token = 0;
    assert(RegisterContext({}, token) == InvalidArgument && token == 0);
    assert(Attach(99999, device) == InvalidHandle && device == 0);
    assert(RegisterContext(Provider(1), token) == 0 && token);
    std::thread registrationWorker([&] {
        Id id = 0;
        assert(Attach(token, id) == WrongContext && id == 0);
    });
    registrationWorker.join();
    assert(Attach(token, device) == 0 && device);
    ReleaseContext(token);
    assert(Attach(token, other) == InvalidHandle && other == 0);
    assert(AttachMock(1, other) == AlreadyAttached && other == 0);
    assert(CloseDevice(device) == 0);
    assert(AttachMock(2, device) == WrongContext && device == 0);
    Mock::missing = "glDrawArrays";
    assert(AttachMock(1, device) == Unsupported && device == 0);
    Mock::missing.clear();
    Mock::minor = 2;
    assert(AttachMock(1, device) == Unsupported);
    Mock::minor = 3;
    Mock::profile = 0;
    assert(AttachMock(1, device) == Unsupported);
    Mock::profile = 1;
    assert(AttachMock(1, device) == 0 && device);
    assert(AttachMock(1, other) == AlreadyAttached && other == 0);
    assert(Clear(device, 0, 0, 0, 1, 3) == 0 && Mock::clearMask == (GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT));
    assert(SetViewport(device, 0, 0, -1, 2) == InvalidArgument);
    assert(SetViewport(device, 0, 0, 10, 20) == 0 && LastMessage().empty());
    Mock::compileOk = false;
    assert(CreateProgram(device, "vs", "fs", p) == ShaderError && p == 0 && Mock::shaders.empty());
    assert(LastMessage().find("compile failed") != std::string::npos);
    Mock::compileOk = true;
    Mock::linkOk = false;
    assert(CreateProgram(device, "vs", "fs", p) == ShaderError && Mock::programs.empty() && Mock::shaders.empty());
    Mock::linkOk = true;
    assert(CreateProgram(device, "vs", "fs", p) == 0 && p && Mock::shaders.empty());
    assert(SetUniformFloat(device, p, "missing", 1) == InvalidArgument);
    assert(SetUniformVec4(device, p, "tint", 1, 1, 1, 1) == 0);
    assert(CreateMeshHex(device, "zzzzzzzz", 4, m) == InvalidArgument && m == 0);
    assert(CreateMeshHex(device, "00000000", 8, m) == InvalidArgument && m == 0);
    assert(CreateMeshHex(device, std::string(48, '0'), 8, m) == 0 && Mock::bytes == 24);
    assert(SetAttribute(device, m, 0, 3, 0) == InvalidArgument);
    assert(SetAttribute(device, m, 0, 2, 0) == 0);
    assert(Draw(device, p, m, 3, 0, 4) == InvalidArgument);
    assert(Draw(device, p, m, 3, 0, 3) == 0 && Mock::draws == 1);
    assert(!Mock::boundProgram && !Mock::boundVao && !Mock::boundBuffer);
    current = 2;
    assert(AttachMock(2, other) == 0 && other != device);
    assert(Draw(other, p, m, 3, 0, 3) == InvalidHandle);
    assert(CloseDevice(device) == WrongContext);
    current = 1;
    std::thread worker([&] {
        assert(SetViewport(device, 0, 0, 1, 1) == WrongContext);
        AbandonMesh(device, m);
    });
    worker.join();
    assert(Mock::buffers.size() == 1);
    assert(Draw(device, p, m, 3, 0, 3) == InvalidHandle);
    assert(Mock::buffers.empty() && Mock::vaos.empty());
    assert(CloseMesh(device, m) == 0);
    assert(CloseProgram(device, p) == 0);
    assert(CloseProgram(device, p) == 0);
    assert(Mock::programs.empty());
    assert(CloseDevice(device) == 0);
    assert(CloseDevice(device) == 0);
    Id fresh = 0;
    assert(AttachMock(1, fresh) == 0 && fresh != device);
    assert(SetViewport(device, 0, 0, 1, 1) == InvalidHandle);
    assert(CreateProgram(fresh, "vs", "fs", p) == 0);
    assert(CreateMeshHex(fresh, std::string(48, '0'), 8, m) == 0);
    AbandonDevice(fresh);
    assert(AttachMock(1, device) == 0 && device != fresh);
    assert(Mock::programs.empty() && Mock::buffers.empty());
    assert(CloseDevice(device) == 0);
    current = 2;
    assert(CloseDevice(other) == 0);
    current = 1;
    assert(AttachMock(1, device) == 0);
    alive.erase(1);
    assert(SetViewport(device, 0, 0, 1, 1) == InvalidHandle);
    assert(CloseDevice(device) == 0);
    assert(providers.empty());
    assert(devices.empty() && Mock::shaders.empty() && Mock::programs.empty() && Mock::vaos.empty() && Mock::buffers.empty());
    std::cout<<"Graphics contract mock: PASS\n";
}
