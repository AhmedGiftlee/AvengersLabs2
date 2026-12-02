# Third-party dependencies (local install)

This folder’s **binaries and headers are gitignored** until redistribution rights are confirmed (`docs/THIRD_PARTY_NOTICES.md`).

## Setup

From the repo root, with the Lab 4 template ZIP in `_reference/`:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/setup_deps.ps1
```

That creates:

| Path | Purpose |
|------|---------|
| `include/glad`, `KHR`, `glm`, `GLFW`, `assimp` | Headers |
| `lib/assimp-vc143-mt.lib`, `lib/glfw3.lib` | Import/static libs |
| `bin/assimp-vc143-mt.dll` | Runtime DLL (post-build copies beside exe) |

## Decision

Use **bundled Lab 4 artifacts only**. Do not mix vcpkg Assimp with these files. `unit.lib` from the Lab 4 zip is not linked.

## CRT note

`dumpbin /DIRECTIVES` on `glfw3.lib` shows `/DEFAULTLIB:MSVCRT` (release `/MD`). Assimp’s import library showed **no** DEFAULTLIB CRT directive in our inspection.

Debug (`/MDd`) therefore reports **LNK4098** (MSVCRT vs debug CRT). Forcing Debug to `/MD` while `_DEBUG` remains set breaks the link (`_CrtDbgReport` unresolved). We keep university Debug defaults and treat LNK4098 as a known, non-fatal warning from the supplied `glfw3.lib`.
