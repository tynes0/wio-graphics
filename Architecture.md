# WioGraphics architecture and milestones

## Goal

A Wio-first, independently versioned static/source library, with a common Wio-facing API for Native and VM. The long-term renderer must support WioGUI's text, clipping, batching, high-DPI, and multi-window needs while remaining useful for 2D and 3D games. Graphics does not depend on GUI, Application, or System. The selected context provider owns platform/context/input/present; WioGraphics owns GPU resources and draw state. WioWindow is an optional adapter only. IDE and debugger remain independent projects.

```text
WioIDE / games / tools
           |
        WioGUI (future)
           |
     WioGraphics public realm
           |
     Wio native binding (same for Native and VM)
           |
     Graphics device + resource registry
           |
      OpenGL 3.3+ implementation
           |
     External ContextProvider contract
           |
     optional WioWindow / custom EGL / SDL / other
```

Execution backend (Wio Native vs VM) and graphics backend (OpenGL vs future Vulkan/D3D) are distinct. v0.1 does not pretend to have a fully backend-neutral pipeline: GLSL sources and immediate drawing are deliberately first-backend features. Keep OpenGL enumerants, object names, and function pointers out of the public API. The OpenGL implementation is header-backed because WioWindow currently uses that integration contract; split native backend files after the first vertical slice is qualified. Do not add an abstraction that merely mirrors GL functions one-to-one. Future common descriptors should be expressed in terms of resources, usage, pipeline and render passes.

## Development stages

| Stage | Work | Acceptance |
|---|---|---|
| 0.1 — bootstrap | Context attachment, loader, program/mesh IDs, GLSL errors, static float VBO, draw, viewport, blend, depth, scissor | Native mock + real OpenGL pixel test passed; Wio Native/VM and Windows test pending |
| 0.2 — GPU resources | Typed binary bulk upload (validate Wio Buffer/Span ABI first), vertex/index buffers, dynamic updates, texture2D, sampler, formats and mipmaps | Indexed textured quad renders identically in both Wio backends; bounds/lifetime tests |
| 0.3 — pipelines | Shader descriptors, reflection/cache, uniforms incl. matrices and buffer blocks, pipeline state, framebuffer/render target, indexed/instanced draws | Render-to-texture and depth/stencil smoke; no raw GL handle in API |
| 0.4 — 2D foundation | Orthographic camera, sprite/quad batching, scissor rectangles, texture atlas, dynamic buffers, profiling counters | 10k quads benchmark in Native/VM with draw/bridge/allocation counts; no per-vertex FFI |
| 0.5 — text and GUI readiness | Glyph atlas upload, glyph-run drawing, clipping, DPI, multi-window rendering; font shaping/rasterization policy (FreeType/HarfBuzz or separate WioText) | Unicode text, resized windows, nested clips, multiple contexts, deterministic teardown |
| 0.6 — 3D foundation | Camera/matrices, mesh layouts, depth/cull/blend state, material and render passes | Textured cube and offscreen render regression; explicit capability matrix |
| RC — stabilize | GL debug diagnostics, API consistency, release artifacts, actual Windows Native/VM parity, platform qualification | Freeze only after tests and WioGUI vertical slice identify no blocking API gaps |

Vulkan/DirectX are deferred until the OpenGL API is sufficiently exercised. Design common pipeline and resource descriptors around explicit usage and lifetime, but do not implement fake Vulkan/DirectX stubs. Separate source language and shader format; GLSL today, additional formats later. WioGUI owns widgets, focus, layout and document/editor behavior. WioGraphics owns rendering; WioWindow owns OS input/events. Font shaping/rasterization may become WioText rather than embedding all typography in the renderer.

## Decisions and blockers

- Device bound to one external context generation; attachment-thread only. A stable provider domain/key identifies the context. Core has no WioWindow dependency. One shared native producer is required until explicit cross-module context/registry ABI is designed.
- Program and Mesh wrappers retain Device; Device stores native provider callbacks, not Window. Caller retains provider state and context; explicit close precedes context shutdown. No cycles.
- Monotonic IDs and per-device resource registry; no OpenGL IDs visible to Wio. Finalizers defer deletion.
- Current raw vertex transport is hex, not a permanent high-performance public surface. Replace with checked bulk upload before texture/batching work; do not introduce one native call per vertex/glyph.
- Wio compiler is unavailable in the authoring environment, so source/binding and manifest acceptance are pending with the user's current toolchain.
- For real release qualification test wrong-context, two windows, shutdown/reinit, shader failure, resource aliasing, invalid offsets, zero-size framebuffer and native/VM error parity; preserve test logs and compiler version.
