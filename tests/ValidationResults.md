# Validation — 0.1.2-dev

| Check | Result |
|---|---|
| Core compiled and mock ran without WioWindow/GLFW headers or libraries (GCC C++20 strict warnings) | PASS |
| Clang ASan + UBSan mock | PASS |
| Actual Mesa EGL OpenGL 4.5 Core, independent provider, real shader/VBO/draw and red center/black corner pixels | PASS |
| Optional WioWindow adapter compile-only with actual 0.4.0-rc.1 header and its mock intrinsics header | PASS |
| Wio static targets / Triangle Native and VM | NOT RUN — Wio compiler unavailable |
| Windows desktop / actual GLFW adapter runtime | NOT RUN — host differs |

All four native checks were rerun after the style refactor; the Wio Native/VM and Windows runtime checks remain unverified.

Commands from root:

```sh
g++ -std=c++20 -Wall -Wextra -Werror -pthread -Inative/include tests/GraphicsContractMock.cpp -o /tmp/wgmock
/tmp/wgmock
clang++ -std=c++20 -Wall -Wextra -Werror -pthread -fsanitize=address,undefined -fno-omit-frame-pointer -Inative/include tests/GraphicsContractMock.cpp -o /tmp/wgmock-san
/tmp/wgmock-san
g++ -std=c++20 -Wall -Wextra -Werror -pthread -Inative/include tests/HeadlessOpenGL.cpp -ldl -o /tmp/wg-headless
LIBGL_ALWAYS_SOFTWARE=1 /tmp/wg-headless
g++ -std=c++20 -Wall -Wextra -Werror -pthread -Inative/include -Iadapters/WioWindow/native/include -I../wio-window/native/include -I../wio-window/tests/mock -fsyntax-only tests/WindowAdapterCompile.cpp
```

EGL test exit 77 means unavailable, not pass. Mock covers malformed registrations, invalid/released tokens, thread affinity, duplicate context attachment, missing procedures, incompatible GL profile/version, shader rollback, draw bounds, stale and cross-device handles, deferred deletion, context destruction and explicit close. EGL uses its real current-context API, not a fake Window module. Wio syntax/binding checks and desktop presentation remain local acceptance steps.
