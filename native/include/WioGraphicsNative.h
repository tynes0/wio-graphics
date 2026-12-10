#pragma once
// WioGraphics: independent OpenGL context provider contract.
#include <algorithm>
#include <array>
#include <bit>
#include <utility>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace WioGraphics::Native {
    using Id = std::uint64_t;
    using Code = std::int32_t;
    using U = unsigned int;
    using I = int;
    using Size = std::ptrdiff_t;
#if defined(_WIN32)
#define WG_GL_CALL __stdcall
#else
#define WG_GL_CALL
#endif
    inline constexpr Code InvalidArgument = -100;
    inline constexpr Code WrongContext = -101;
    inline constexpr Code InvalidHandle = -102;
    inline constexpr Code Unsupported = -103;
    inline constexpr Code ShaderError = -104;
    inline constexpr Code DriverError = -105;
    inline constexpr Code OutOfMemory = -106;
    inline constexpr Code AlreadyAttached = -107;
    inline constexpr Code InternalError = -108;
    inline thread_local std::string error;

    inline Code Fail(Code code, const char* message) {
        error = message;
        return code;
    }

    inline std::string LastMessage() {
        return error;
    }

    // OpenGL enum values are private; public Wio enums do not encode them.
    inline constexpr U GL_VERTEX_SHADER = 0x8B31;
    inline constexpr U GL_FRAGMENT_SHADER = 0x8B30;
    inline constexpr U GL_COMPILE_STATUS = 0x8B81;
    inline constexpr U GL_LINK_STATUS = 0x8B82;
    inline constexpr U GL_INFO_LOG_LENGTH = 0x8B84;
    inline constexpr U GL_ARRAY_BUFFER = 0x8892;
    inline constexpr U GL_STATIC_DRAW = 0x88E4;
    inline constexpr U GL_FLOAT = 0x1406;
    inline constexpr U GL_COLOR_BUFFER_BIT = 0x4000;
    inline constexpr U GL_DEPTH_BUFFER_BIT = 0x0100;
    inline constexpr U GL_STENCIL_BUFFER_BIT = 0x0400;
    inline constexpr U GL_MAJOR_VERSION = 0x821B;
    inline constexpr U GL_MINOR_VERSION = 0x821C;
    inline constexpr U GL_MAX_VERTEX_ATTRIBS = 0x8869;
    inline constexpr U GL_CONTEXT_PROFILE_MASK = 0x9126;
    inline constexpr U GL_CONTEXT_CORE_PROFILE_BIT = 1;
    inline constexpr U GL_BLEND = 0x0BE2;
    inline constexpr U GL_DEPTH_TEST = 0x0B71;
    inline constexpr U GL_SCISSOR_TEST = 0x0C11;
    inline constexpr U GL_SRC_ALPHA = 0x0302;
    inline constexpr U GL_ONE_MINUS_SRC_ALPHA = 0x0303;
#define WG_PROC(ret, name, ...) \
    using name##Fn = ret(WG_GL_CALL*)(__VA_ARGS__); \
    name##Fn name = nullptr;
    struct GL {
        WG_PROC(U, GetError)
        WG_PROC(void, GetIntegerv, U, I*)
        WG_PROC(void, Viewport, I, I, I, I)
        WG_PROC(void, ClearColor, float, float, float, float)
        WG_PROC(void, Clear, U)
        WG_PROC(void, Enable, U)
        WG_PROC(void, Disable, U)
        WG_PROC(void, BlendFunc, U, U)
        WG_PROC(void, Scissor, I, I, I, I)
        WG_PROC(U, CreateShader, U)
        WG_PROC(void, ShaderSource, U, I, const char* const*, const I*)
        WG_PROC(void, CompileShader, U)
        WG_PROC(void, GetShaderiv, U, U, I*)
        WG_PROC(void, GetShaderInfoLog, U, I, I*, char*)
        WG_PROC(void, DeleteShader, U)
        WG_PROC(U, CreateProgram)
        WG_PROC(void, AttachShader, U, U)
        WG_PROC(void, LinkProgram, U)
        WG_PROC(void, GetProgramiv, U, U, I*)
        WG_PROC(void, GetProgramInfoLog, U, I, I*, char*)
        WG_PROC(void, DeleteProgram, U)
        WG_PROC(void, UseProgram, U)
        WG_PROC(I, GetUniformLocation, U, const char*)
        WG_PROC(void, Uniform1f, I, float)
        WG_PROC(void, Uniform4f, I, float, float, float, float)
        WG_PROC(void, GenVertexArrays, I, U*)
        WG_PROC(void, DeleteVertexArrays, I, const U*)
        WG_PROC(void, BindVertexArray, U)
        WG_PROC(void, GenBuffers, I, U*)
        WG_PROC(void, DeleteBuffers, I, const U*)
        WG_PROC(void, BindBuffer, U, U)
        WG_PROC(void, BufferData, U, Size, const void*, U)
        WG_PROC(void, EnableVertexAttribArray, U)
        WG_PROC(void, VertexAttribPointer, U, I, U, unsigned char, I, const void*)
        WG_PROC(void, DrawArrays, U, I, I)
    };
#undef WG_PROC
    struct Program {
        U name = 0;
        bool abandoned = false;
    };

    struct Mesh {
        U vao = 0, vbo = 0;
        I stride = 0, count = 0;
        bool abandoned = false;
    };

    // Provider code and its context registry must outlive attached devices.
    // Domain + key identify a context generation, never a reused raw OS handle.
    // Callbacks run on the attachment thread under the graphics mutex; no reentry.
    using Proc = void (*)();

    struct ContextProvider {
        const void* domain = nullptr;
        Id key = 0;
        bool (*isAlive)(Id) = nullptr;
        bool (*isCurrent)(Id) = nullptr;
        Proc (*resolve)(Id, const char*) = nullptr;
    };

    inline bool SameContext(const ContextProvider& left, const ContextProvider& right) {
        return left.domain == right.domain && left.key == right.key;
    }

    inline bool ValidProvider(const ContextProvider& provider) {
        return provider.domain && provider.key && provider.isAlive && provider.isCurrent && provider.resolve;
    }

    struct Device {
        ContextProvider provider{};
        std::thread::id owner{};
        GL gl{};
        I major = 0, minor = 0, attributes = 0;
        bool abandoned = false;
        std::unordered_map<Id, Program> programs;
        std::unordered_map<Id, Mesh> meshes;
    };

    inline std::mutex mutex;
    inline std::unordered_map<Id, Device> devices;
    struct Registration {
        ContextProvider provider;
        std::thread::id owner;
    };

    inline std::unordered_map<Id, Registration> providers;
    inline Id next = 1;

    inline Id Next() {
        if (next == std::numeric_limits<Id>::max()) return 0;

        return next++;
    }

    // All GL calls require the attachment thread + exact current context.
    // Finalizers only mark records. No GL operation is performed by a destructor.
    template <class Function>
    inline Code Guard(Function&& function) noexcept {
        try {
            std::lock_guard lock(mutex);
            error.clear();
            return function();
        } catch (const std::bad_alloc&) {
            try {
                error = "Graphics allocation failed";
            } catch (...) {
            }
            return OutOfMemory;
        } catch (...) {
            try {
                error = "Graphics internal failure";
            } catch (...) {
            }
            return InternalError;
        }
    }

    inline Code RegisterContext(ContextProvider provider, Id& out) {
        out = 0;
        return Guard([&]() -> Code {
            if (!ValidProvider(provider)) return Fail(InvalidArgument, "Incomplete context provider");

            const Id id = Next();
            if (!id) return Fail(InternalError, "Graphics ID space exhausted");

            providers.emplace(id, Registration{provider, std::this_thread::get_id()});
            out = id;
            return 0;
        });
    }

    // Releases registration only; attached devices hold their own provider copy.
    inline void ReleaseContext(Id token) noexcept {
        try {
            std::lock_guard lock(mutex);
            providers.erase(token);
        } catch (...) {
        }
    }

    inline bool Owner(const Device& device) {
        return device.owner == std::this_thread::get_id();
    }

    inline Code Current(const Device& device) {
        if (!Owner(device)) return Fail(WrongContext, "Graphics device belongs to another thread");
        if (!device.provider.isAlive(device.provider.key)) return Fail(InvalidHandle, "Context is no longer alive");
        if (!device.provider.isCurrent(device.provider.key)) return Fail(WrongContext, "Graphics context is not current");

        return 0;
    }

    inline Code CheckGL(GL& gl) {
        const U glError = gl.GetError();
        if (!glError) return 0;
        // Do not loop forever on a lost context.
        for (int i = 0; i < 16 && gl.GetError(); ++i) {
        }
        error = "OpenGL error "+std::to_string(glError);
        return DriverError;
    }

    inline void DrainErrors(GL& gl) {
        for (int i = 0; i < 16 && gl.GetError(); ++i) {
        }
    }

    inline void Delete(GL& gl, Program& program) {
        if (program.name) {
            gl.DeleteProgram(program.name);
        }
    }

    inline void Delete(GL& gl, Mesh& mesh) {
        if (mesh.vao) {
            gl.DeleteVertexArrays(1, &mesh.vao);
        }
        if (mesh.vbo) {
            gl.DeleteBuffers(1, &mesh.vbo);
        }
    }

    inline void DeleteAll(Device& device) {
        device.gl.UseProgram(0);
        device.gl.BindVertexArray(0);
        device.gl.BindBuffer(GL_ARRAY_BUFFER, 0);
        for (auto& [id, program] : device.programs) {
            Delete(device.gl, program);
        }
        for (auto& [id, mesh] : device.meshes) {
            Delete(device.gl, mesh);
        }
        device.programs.clear();
        device.meshes.clear();
    }

    inline void Sweep() {
        for (auto it = devices.begin(); it != devices.end(); ) {
            auto& device = it->second;
            if (!Owner(device)) {
                ++it;
                continue;
            }
            if (!device.provider.isAlive(device.provider.key)) {
                it = devices.erase(it);
                continue;
            }
            if (device.provider.isCurrent(device.provider.key)) {
                if (device.abandoned) {
                    DeleteAll(device);
                    it = devices.erase(it);
                    continue;
                }
                for (auto programIt = device.programs.begin(); programIt != device.programs.end(); ) {
                    if (programIt->second.abandoned) {
                        Delete(device.gl, programIt->second);
                        programIt = device.programs.erase(programIt);
                    } else {
                        ++programIt;
                    }
                }
                for (auto meshIt = device.meshes.begin(); meshIt != device.meshes.end(); ) {
                    if (meshIt->second.abandoned) {
                        Delete(device.gl, meshIt->second);
                        meshIt = device.meshes.erase(meshIt);
                    } else {
                        ++meshIt;
                    }
                }
            }
            ++it;
        }
    }

    inline Code FindDevice(Id id, Device*& out) {
        auto it = devices.find(id);
        if (it == devices.end() || it->second.abandoned) return Fail(InvalidHandle, "Graphics device is closed or invalid");
        if (auto code = Current(it->second)) return code;

        Sweep();
        it = devices.find(id);
        if (it == devices.end()) return Fail(InvalidHandle, "Graphics device is closed or invalid");

        out = &it->second;
        DrainErrors(out->gl);
        return 0;
    }

    inline Code Load(const ContextProvider& provider, GL& gl) {
#define LOAD(name) { \
    Proc procedure = provider.resolve(provider.key, "gl" #name); \
    if (!procedure) return Fail(Unsupported, "Missing OpenGL procedure gl" #name); \
    gl.name = reinterpret_cast<GL::name##Fn>(procedure); \
}
        LOAD(GetError)
        LOAD(GetIntegerv)
        LOAD(Viewport)
        LOAD(ClearColor)
        LOAD(Clear)
        LOAD(Enable)
        LOAD(Disable)
        LOAD(BlendFunc)
        LOAD(Scissor)
        LOAD(CreateShader)
        LOAD(ShaderSource)
        LOAD(CompileShader)
        LOAD(GetShaderiv)
        LOAD(GetShaderInfoLog)
        LOAD(DeleteShader)
        LOAD(CreateProgram)
        LOAD(AttachShader)
        LOAD(LinkProgram)
        LOAD(GetProgramiv)
        LOAD(GetProgramInfoLog)
        LOAD(DeleteProgram)
        LOAD(UseProgram)
        LOAD(GetUniformLocation)
        LOAD(Uniform1f)
        LOAD(Uniform4f)
        LOAD(GenVertexArrays)
        LOAD(DeleteVertexArrays)
        LOAD(BindVertexArray)
        LOAD(GenBuffers)
        LOAD(DeleteBuffers)
        LOAD(BindBuffer)
        LOAD(BufferData)
        LOAD(EnableVertexAttribArray)
        LOAD(VertexAttribPointer)
        LOAD(DrawArrays)
#undef LOAD
        return 0;
    }

    // Caller already holds the registry mutex.
    inline Code AttachLocked(ContextProvider provider, Id& out) {
        if (!ValidProvider(provider)) return Fail(InvalidArgument, "Incomplete context provider");

        Device device;
        device.provider = provider;
        device.owner = std::this_thread::get_id();
        if (auto code = Current(device)) return code;

        Sweep();
        for (const auto& [id, existing] : devices) {
            if (SameContext(existing.provider, provider)) return Fail(AlreadyAttached, "Context already has a graphics device");
        }
        if (auto code = Load(provider, device.gl)) return code;

        DrainErrors(device.gl);
        I profile = 0;
        device.gl.GetIntegerv(GL_MAJOR_VERSION, &device.major);
        device.gl.GetIntegerv(GL_MINOR_VERSION, &device.minor);
        if (auto code = CheckGL(device.gl)) return code;
        if (device.major < 3 || (device.major == 3 && device.minor < 3)) return Fail(Unsupported, "OpenGL 3.3 Core or newer required");

        device.gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
        device.gl.GetIntegerv(GL_MAX_VERTEX_ATTRIBS, &device.attributes);
        if (auto code = CheckGL(device.gl)) return code;
        if (!(profile&GL_CONTEXT_CORE_PROFILE_BIT) || device.attributes <= 0) return Fail(Unsupported, "OpenGL core profile required");

        const Id id = Next();
        if (!id) return Fail(InternalError, "Graphics ID space exhausted");

        devices.emplace(id, std::move(device));
        out = id;
        return 0;
    }

    inline Code AttachProvider(ContextProvider provider, Id& out) {
        out = 0;
        return Guard([&]() -> Code {
            return AttachLocked(provider, out);
        });
    }

    inline Code Attach(Id token, Id& out) {
        out = 0;
        return Guard([&]() -> Code {
            auto it = providers.find(token);
            if (it == providers.end()) return Fail(InvalidHandle, "Invalid context provider token");
            if (it->second.owner != std::this_thread::get_id()) return Fail(WrongContext, "Context provider belongs to another thread");

            return AttachLocked(it->second.provider, out);
        });
    }

    inline Code CloseDevice(Id id) {
        return Guard([&]() -> Code {
            auto it = devices.find(id);
            if (it == devices.end()) return 0;
            if (!Owner(it->second)) return Fail(WrongContext, "Close device on its owner thread");
            if (!it->second.provider.isAlive(it->second.provider.key)) {
                devices.erase(it);
                return 0;
            }
            if (auto code = Current(it->second)) return code;

            DrainErrors(it->second.gl);
            DeleteAll(it->second);
            auto code = CheckGL(it->second.gl);
            devices.erase(it);
            return code;
        });
    }

    inline void AbandonDevice(Id id) noexcept {
        try {
            std::lock_guard lock(mutex);
            auto it = devices.find(id);
            if (it != devices.end()) {
                it->second.abandoned = true;
            }
        } catch (...) {
        }
    }

    inline void AbandonProgram(Id device, Id id) noexcept {
        try {
            std::lock_guard lock(mutex);
            auto deviceIt = devices.find(device);
            if (deviceIt != devices.end()) {
                auto programIt = deviceIt->second.programs.find(id);
                if (programIt != deviceIt->second.programs.end()) {
                    programIt->second.abandoned = true;
                }
            }
        } catch (...) {
        }
    }

    inline void AbandonMesh(Id device, Id id) noexcept {
        try {
            std::lock_guard lock(mutex);
            auto deviceIt = devices.find(device);
            if (deviceIt != devices.end()) {
                auto meshIt = deviceIt->second.meshes.find(id);
                if (meshIt != deviceIt->second.meshes.end()) {
                    meshIt->second.abandoned = true;
                }
            }
        } catch (...) {
        }
    }

    inline Code CloseProgram(Id device, Id id) {
        return Guard([&]() -> Code {
            auto it = devices.find(device);
            if (it == devices.end() || !it->second.programs.count(id)) return 0;
            if (!Owner(it->second)) return Fail(WrongContext, "Close resource on its owner thread");
            if (!it->second.provider.isAlive(it->second.provider.key)) {
                devices.erase(it);
                return 0;
            }
            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            auto programIt = record->programs.find(id);
            if (programIt == record->programs.end()) return 0;

            Delete(record->gl, programIt->second);
            record->programs.erase(programIt);
            return CheckGL(record->gl);
        });
    }

    inline Code CloseMesh(Id device, Id id) {
        return Guard([&]() -> Code {
            auto it = devices.find(device);
            if (it == devices.end() || !it->second.meshes.count(id)) return 0;
            if (!Owner(it->second)) return Fail(WrongContext, "Close resource on its owner thread");
            if (!it->second.provider.isAlive(it->second.provider.key)) {
                devices.erase(it);
                return 0;
            }
            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            auto meshIt = record->meshes.find(id);
            if (meshIt == record->meshes.end()) return 0;

            Delete(record->gl, meshIt->second);
            record->meshes.erase(meshIt);
            return CheckGL(record->gl);
        });
    }

    inline Code GetVersion(Id id, I& major, I& minor) {
        return Guard([&]() -> Code {
            Device* record;
            if (auto code = FindDevice(id, record)) return code;

            major = record->major;
            minor = record->minor;
            return 0;
        });
    }

    inline Code SetViewport(Id id, I x, I y, I width, I height) {
        return Guard([&]() -> Code {
            if (width < 0 || height < 0) return Fail(InvalidArgument, "Negative viewport size");

            Device* record;
            if (auto code = FindDevice(id, record)) return code;

            record->gl.Viewport(x, y, width, height);
            return CheckGL(record->gl);
        });
    }

    inline bool Finite(float red, float green, float blue, float alpha) {
        return std::isfinite(red) && std::isfinite(green) && std::isfinite(blue) && std::isfinite(alpha);
    }

    inline Code Clear(Id id, float r, float g, float b, float a, I flags) {
        return Guard([&]() -> Code {
            if (!Finite(r, g, b, a) || flags < 1 || (flags&~7)) return Fail(InvalidArgument, "Invalid clear color or flags");

            Device* record;
            if (auto code = FindDevice(id, record)) return code;

            U mask = 0;
            if (flags&1) {
                mask |= GL_COLOR_BUFFER_BIT;
            }
            if (flags&2) {
                mask |= GL_DEPTH_BUFFER_BIT;
            }
            if (flags&4) {
                mask |= GL_STENCIL_BUFFER_BIT;
            }
            record->gl.ClearColor(r, g, b, a);
            record->gl.Clear(mask);
            return CheckGL(record->gl);
        });
    }

    inline Code SetBlend(Id id, bool enabled) {
        return Guard([&]() -> Code {
            Device* record;
            if (auto code = FindDevice(id, record)) return code;
            if (enabled) {
                record->gl.Enable(GL_BLEND);
                record->gl.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            } else {
                record->gl.Disable(GL_BLEND);
            }
            return CheckGL(record->gl);
        });
    }

    inline Code SetDepthTest(Id id, bool enabled) {
        return Guard([&]() -> Code {
            Device* record;
            if (auto code = FindDevice(id, record)) return code;

            (enabled ? record->gl.Enable:record->gl.Disable)(GL_DEPTH_TEST);
            return CheckGL(record->gl);
        });
    }

    inline Code SetScissor(Id id, bool enabled, I x, I y, I width, I height) {
        return Guard([&]() -> Code {
            if (width < 0 || height < 0) return Fail(InvalidArgument, "Negative scissor size");

            Device* record;
            if (auto code = FindDevice(id, record)) return code;
            if (enabled) {
                record->gl.Scissor(x, y, width, height);
                record->gl.Enable(GL_SCISSOR_TEST);
            } else {
                record->gl.Disable(GL_SCISSOR_TEST);
            }
            return CheckGL(record->gl);
        });
    }

    struct ShaderTemp {
        GL& gl;
        U id = 0;
        ~ShaderTemp() {
            if (id) {
                gl.DeleteShader(id);
            }
        }
    };

    struct ProgramTemp {
        GL& gl;
        U id = 0;
        ~ProgramTemp() {
            if (id) {
                gl.DeleteProgram(id);
            }
        }
    };

    struct MeshTemp {
        GL& gl;
        Mesh mesh{};
        ~MeshTemp() {
            Delete(gl, mesh);
        }
    };

    inline Code Log(GL& gl, U id, bool program, const char* prefix) {
        I length = 0;
        (program ? gl.GetProgramiv:gl.GetShaderiv)(id, GL_INFO_LOG_LENGTH, &length);
        std::string message(static_cast<std::size_t>(length > 0 ? (std::min)(length, 65536):1), '\0');
        I written = 0;
        (program ? gl.GetProgramInfoLog:gl.GetShaderInfoLog)(id, static_cast<I>(message.size()), &written, message.data());
        message.resize(static_cast<std::size_t>((std::max)(0, (std::min)(written, static_cast<I>(message.size())))));
        error = std::string(prefix)+message;
        return ShaderError;
    }

    inline Code Compile(GL& gl, U type, const std::string& source, ShaderTemp& shader) {
        shader.id = gl.CreateShader(type);
        if (!shader.id) return Fail(DriverError, "glCreateShader failed");

        const char* text = source.data();
        const I length = static_cast<I>(source.size());
        gl.ShaderSource(shader.id, 1, &text, &length);
        gl.CompileShader(shader.id);
        I compiled = 0;
        gl.GetShaderiv(shader.id, GL_COMPILE_STATUS, &compiled);
        if (auto code = CheckGL(gl)) return code;

        return compiled ? 0:Log(gl, shader.id, false, type == GL_VERTEX_SHADER?"Vertex shader: ":"Fragment shader: ");
    }

    inline Code CreateProgram(Id id, const std::string& vertex, const std::string& fragment, Id& out) {
        out = 0;
        return Guard([&]() -> Code {
            if (vertex.empty() || fragment.empty() || vertex.size()>4 * 1024 * 1024 || fragment.size()>4 * 1024 * 1024 || vertex.find('\0') != std::string::npos || fragment.find('\0') != std::string::npos) return Fail(InvalidArgument, "Invalid shader source");

            Device* record;
            if (auto code = FindDevice(id, record)) return code;

            auto& gl = record->gl;
            ShaderTemp vertexShader{gl}, fragmentShader{gl};
            if (auto code = Compile(gl, GL_VERTEX_SHADER, vertex, vertexShader)) return code;
            if (auto code = Compile(gl, GL_FRAGMENT_SHADER, fragment, fragmentShader)) return code;

            ProgramTemp program{gl, gl.CreateProgram()};
            if (!program.id) return Fail(DriverError, "glCreateProgram failed");

            gl.AttachShader(program.id, vertexShader.id);
            gl.AttachShader(program.id, fragmentShader.id);
            gl.LinkProgram(program.id);
            I linked = 0;
            gl.GetProgramiv(program.id, GL_LINK_STATUS, &linked);
            if (auto code = CheckGL(gl)) return code;
            if (!linked) return Log(gl, program.id, true, "Program link: ");

            const Id key = Next();
            if (!key) return Fail(InternalError, "Graphics ID space exhausted");

            record->programs.emplace(key, Program{program.id, false});
            program.id = 0;
            out = key;
            return 0;
        });
    }

    inline Code FindProgram(Device& device, Id id, U& program) {
        auto programIt = device.programs.find(id);
        if (programIt == device.programs.end() || programIt->second.abandoned) return Fail(InvalidHandle, "Invalid shader program");

        program = programIt->second.name;
        return 0;
    }

    inline Code UniformLocation(Device& device, Id id, const std::string& name, U& program, I& location) {
        if (name.empty() || name.find('\0') != std::string::npos) return Fail(InvalidArgument, "Invalid uniform name");
        if (auto code = FindProgram(device, id, program)) return code;

        location = device.gl.GetUniformLocation(program, name.c_str());
        if (auto code = CheckGL(device.gl)) return code;
        if (location < 0) return Fail(InvalidArgument, "Uniform absent or inactive");

        return 0;
    }

    inline Code SetUniformFloat(Id device, Id program, const std::string& name, float value) {
        return Guard([&]() -> Code {
            if (!std::isfinite(value)) return Fail(InvalidArgument, "Non-finite uniform");

            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            U programName;
            I location;
            if (auto code = UniformLocation(*record, program, name, programName, location)) return code;

            record->gl.UseProgram(programName);
            record->gl.Uniform1f(location, value);
            record->gl.UseProgram(0);
            return CheckGL(record->gl);
        });
    }

    inline Code SetUniformVec4(Id device, Id program, const std::string& name, float x, float y, float z, float w) {
        return Guard([&]() -> Code {
            if (!Finite(x, y, z, w)) return Fail(InvalidArgument, "Non-finite uniform");

            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            U programName;
            I location;
            if (auto code = UniformLocation(*record, program, name, programName, location)) return code;

            record->gl.UseProgram(programName);
            record->gl.Uniform4f(location, x, y, z, w);
            record->gl.UseProgram(0);
            return CheckGL(record->gl);
        });
    }

    inline int Hex(char character) {
        if (character >= '0' && character <= '9') return character-'0';
        if (character >= 'a' && character <= 'f') return character-'a'+10;
        if (character >= 'A' && character <= 'F') return character-'A'+10;

        return -1;
    }

    // Explicit temporary transport: hex little-endian float32 vertex bytes. No per-frame upload yet.
    inline Code CreateMeshHex(Id device, const std::string& hex, I stride, Id& out) {
        out = 0;
        return Guard([&]() -> Code {
            if constexpr (std::endian::native != std::endian::little) return Fail(Unsupported, "Hex vertex transport currently requires little endian");
            if (stride <= 0 || stride % 4 || stride > 2048 || hex.empty() || hex.size()>64 * 1024 * 1024 || hex.size()%2 || hex.size()/2 % static_cast<std::size_t>(stride)) return Fail(InvalidArgument, "Invalid vertex data or stride");

            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            std::vector<unsigned char> bytes(hex.size()/2);
            for (std::size_t i = 0; i<bytes.size(); ++i) {
                const int high = Hex(hex[i * 2]), low = Hex(hex[i * 2+1]);
                if (high < 0 || low < 0) return Fail(InvalidArgument, "Invalid hexadecimal vertex data");

                bytes[i] = static_cast<unsigned char>((high<<4)|low);
            }
            auto& gl = record->gl;
            MeshTemp temp{gl};
            auto& mesh = temp.mesh;
            mesh.stride = stride;
            mesh.count = static_cast<I>(bytes.size()/static_cast<std::size_t>(stride));
            gl.GenVertexArrays(1, &mesh.vao);
            gl.GenBuffers(1, &mesh.vbo);
            if (!mesh.vao || !mesh.vbo) return Fail(DriverError, "Vertex object creation failed");

            gl.BindVertexArray(mesh.vao);
            gl.BindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
            gl.BufferData(GL_ARRAY_BUFFER, static_cast<Size>(bytes.size()), bytes.data(), GL_STATIC_DRAW);
            gl.BindBuffer(GL_ARRAY_BUFFER, 0);
            gl.BindVertexArray(0);
            if (auto code = CheckGL(gl)) return code;

            const Id key = Next();
            if (!key) return Fail(InternalError, "Graphics ID space exhausted");

            record->meshes.emplace(key, mesh);
            temp.mesh = {};
            out = key;
            return 0;
        });
    }

    inline Code SetAttribute(Id device, Id mesh, I location, I components, I offset) {
        return Guard([&]() -> Code {
            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            auto it = record->meshes.find(mesh);
            if (it == record->meshes.end() || it->second.abandoned) return Fail(InvalidHandle, "Invalid mesh");

            auto& meshRecord = it->second;
            if (location < 0 || location >= record->attributes || components < 1 || components > 4 || offset < 0 || offset % 4 || offset>meshRecord.stride-components * 4) return Fail(InvalidArgument, "Invalid float vertex attribute");

            auto& gl = record->gl;
            gl.BindVertexArray(meshRecord.vao);
            gl.BindBuffer(GL_ARRAY_BUFFER, meshRecord.vbo);
            gl.VertexAttribPointer(static_cast<U>(location), components, GL_FLOAT, 0, meshRecord.stride, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(offset)));
            gl.EnableVertexAttribArray(static_cast<U>(location));
            gl.BindBuffer(GL_ARRAY_BUFFER, 0);
            gl.BindVertexArray(0);
            return CheckGL(gl);
        });
    }

    inline Code Draw(Id device, Id program, Id mesh, I topology, I first, I count) {
        return Guard([&]() -> Code {
            constexpr std::array<U, 5> modes{0x0000, 0x0001, 0x0003, 0x0004, 0x0005};
            if (topology < 0 || topology >= static_cast<I>(modes.size()) || first < 0 || count < 0) return Fail(InvalidArgument, "Invalid draw arguments");

            Device* record;
            if (auto code = FindDevice(device, record)) return code;

            U programName;
            if (auto code = FindProgram(*record, program, programName)) return code;

            auto meshIt = record->meshes.find(mesh);
            if (meshIt == record->meshes.end() || meshIt->second.abandoned) return Fail(InvalidHandle, "Invalid mesh");
            if (first>meshIt->second.count || count>meshIt->second.count-first) return Fail(InvalidArgument, "Draw range exceeds vertex buffer");

            auto& gl = record->gl;
            gl.UseProgram(programName);
            gl.BindVertexArray(meshIt->second.vao);
            gl.DrawArrays(modes[static_cast<std::size_t>(topology)], first, count);
            gl.BindVertexArray(0);
            gl.UseProgram(0);
            return CheckGL(gl);
        });
    }
#undef WG_GL_CALL
} // namespace WioGraphics::Native
