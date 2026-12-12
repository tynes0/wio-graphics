# WioGraphics

Source-package manifests/examples require **Wio 0.20.34 or newer**. Declare a
local `WioGraphics` dependency instead of copying native/source paths. The core
package's source root is `wio/WioGraphics`, with `Facade.wio` as its facade;
`use WioGraphics;` remains the consumer API. The older root-level facade stays
as a source-layout compatibility shim. The optional `WioGraphicsWindow` package
declares its own Window/Graphics dependencies; Triangle declares all three APIs
it directly uses. Native inputs share one producer, not independent registries.

**0.1.2-dev — WioWindow code-style alignment; independent context attachment, not an API freeze.**

OpenGL 3.3 Core or later is the initial graphics backend. Wio Native and VM use the same native bridge. No Window library, GLFW, Application or System is required by the core. Vulkan/DirectX are deferred.

## Core build (no WioWindow required)

```powershell
wio project check
wio project build --backend native
wio project build --backend vm
```

The library has no `Entry()`. The root manifest only includes its own sources and native header directory. No OpenGL link library is required by the core; procedures are supplied by an external context provider. The core does not create contexts, switch them, or present frames.

## Optional WioWindow adapter

Keep a compatible WioWindow checkout at `../wio-window`, beside this `wio-graphics` directory. The adapter is in `adapters/WioWindow`; its manifest and the Triangle example explicitly opt into WioWindow source/include/link paths. The main facade does not import it. No automatic filesystem probing.

```wio
use WioWindow;
use WioGraphics;
use WioGraphicsWindow;

// After creating an OpenGL window and making its context current:
let device = WioGraphicsWindow::Attach!(window);
// Render; present with window.SwapBuffers!().
device.Close!();
window.Close!();
```

The caller retains the window and owns its lifetime. Device does **not** retain a Window object; keep the wrapper alive until after device closure. Explicit window close invalidates the context. Use the same native producer/cohort for the core, adapter and consumer; independently compiled DLL registries are not qualified. WioWindow is unmodified.

```powershell
cd adapters/WioWindow
wio project check
wio project build --backend native
wio project build --backend vm
cd ../../examples/Triangle
wio project run --backend native -- --smoke
wio project run --backend vm -- --smoke
```

## Own context / SDL / GLFW / EGL

Implement a native provider using `WioGraphicsNative.h` (see `tests/HeadlessOpenGL.cpp` for a real EGL provider). The minimum contract is:

```cpp
using namespace WioGraphics::Native;
inline const char MyContextDomain = 0;
// Implement these with your actual platform API and context registry:
bool Alive(Id contextGeneration);
bool Current(Id contextGeneration);
Proc Resolve(Id contextGeneration, const char* procedure);

inline Code RegisterMyContext(Id contextGeneration, Id& token) {
    return RegisterContext({&MyContextDomain, contextGeneration,
                            Alive, Current, Resolve}, token);
}
```

Bind `RegisterMyContext` using a native Wio declaration with `id: u64, token: ref u64 -> i32`. After successful registration use `WioGraphics::Attach(token)` and `WioGraphics::ReleaseContext(token)` (release even if Attach returns an error). The resulting Device keeps a copy of the provider contract; releasing the registration does not close a Device. Native callers can instead use `AttachProvider(provider, deviceId)` directly. `ReleaseContext` is idempotent. No raw procedure pointer crosses the Wio ABI, and callbacks are native functions rather than unqualified VM closure thunks.

Contract: provider domain must have a stable unique address and context key must be a nonzero, non-recycled generation ID, not a reused OS handle. A single context must consistently use the same domain/key. `Alive` reports that exact context's lifetime; `Current` checks the exact context on the calling thread; `Resolve` returns the requested GL procedure or null. Provider functions/state must outlive every registration and attached device (including deferred cleanup), must not reenter WioGraphics or switch/destroy contexts during callbacks, and must not throw. Registration and attachment occur on the same thread; GL operations are attachment-thread-only. No automatic context migration. The caller serializes context lifetime and graphics calls, closes the device while its context is current, then destroys the context. For shared contexts explicit GL cleanup is essential. For WGL, reject invalid sentinel pointers and provide core function fallback in the provider. Native registry IDs are process/cohort-local, not serializable. Native callback ABI beyond this contract is not yet exposed as a pure Wio interface.

## Rendering and ownership

`CreateShaderProgram(device, vertex, fragment)` compiles GLSL; `CreateMeshHex(device, hex, strideBytes)` uploads temporary packed little-endian float32 data; `mesh.SetFloatAttribute`, `device.SetViewport`, `device.Clear(ref color)`, `device.Draw` perform rendering. Uniform float/vec4, basic blend/depth/scissor are supported. Hex transport is temporary pending efficient binary upload. See Triangle example.

Program/Mesh retain Device; Device has no window dependency. Monotonic IDs and per-device resource registry prevent stale or cross-device handles. Finalizers mark records, never issue GL calls on worker threads. Owner-thread attach or valid operation collects abandoned resources on current contexts; dead-context records may be pruned without GL calls. Explicit Device.Close is required for deterministic cleanup. OpenGL state belongs to the renderer while attached; external GL state is not saved/restored. Clear follows GL scissor/write masks. Textures/index buffers/instancing are future work.

## Contributing

Follow [CONTRIBUTING.md](CONTRIBUTING.md), aligned with WioWindow’s code style.

## Validation

See `tests/ValidationResults.md`. Independent native mock and real Mesa/EGL draw tests passed. Wio compiler and Windows desktop are not available here; test Wio Native and VM on your toolchain before treating this as stable.
