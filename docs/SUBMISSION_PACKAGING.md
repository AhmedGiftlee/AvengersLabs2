# Submission packaging proposal

**Status:** Proposal only — do **not** delete or relocate shared docs while teammates still develop.  
Goal: final university ZIP contains the project the TAs need to build and run, not internal AI workflow materials.

## Inventory (current repository)

### A. Actual project sources (submission **include**)

| Path | Notes |
|------|--------|
| `AvengersLabs2.sln` | VS solution |
| `AvengersLabs2.vcxproj` / `.filters` | v143 project |
| `src/**/*.h`, `src/**/*.cpp`, `src/glad.c` | Application + Lab template sources |
| `shaders/*.vert`, `shaders/*.frag` | model, lighting, ui |
| `README.md` | How to build/run |
| `docs/THIRD_PARTY_NOTICES.md` | Attribution / licensing |
| `docs/CONTROLS.md` | Optional but useful for demo |
| `docs/PROJECT_REQUIREMENTS.md` | Optional team mirror of PDF |
| `third_party/README.md` | Points to `setup_deps.ps1` |
| `scripts/setup_deps.ps1` | Restores local Lab 4 deps |
| `.gitignore` | Keeps ZIP/repo clean |

Runtime assets/deps after setup (local, often gitignored but **required to run**):

- `third_party/include|lib|bin` (from Lab 4 ZIP via setup script)
- `assets/models/...` (approved models; backpack is smoke-only)

### B. Development / team docs (repo **keep**; ZIP **exclude** by default)

| Path | Role |
|------|------|
| `docs/INTERFACES.md`, `ARCHITECTURE.md`, `TEAM_MAP.md`, `TEAM_TASKS.md` | Team coordination |
| `docs/UNIVERSITY_STYLE.md`, `ASSET_REGISTRY.md`, `TEST_CHECKLIST.md` | Process |
| `docs/PROJECT_STATUS.md`, `SUBMISSION_CHECKLIST.md`, `PUBLICATION_SAFETY.md` | Process |
| `docs/AHMED_HANDOFF.md`, `AHMED_CODE_GUIDE.md` | Member study / handoff |
| `docs/YOUSEF_CANCEL_HANDOFF.md` | Cross-member API note |
| `docs/SUBMISSION_PACKAGING.md` | This file |

### C. AI-agent instructions (repo **keep**; ZIP **exclude**)

| Path | Role |
|------|------|
| `AGENTS.md`, `CLAUDE.md` | Agent entry points |
| `.cursor/rules/project.mdc` | Cursor rule |
| Any future `.cursor/`, audit reports, Codex/Cursor chat exports | Internal only |

### D. University reference / archives (repo **exclude** from git & ZIP)

| Path | Role |
|------|------|
| `_reference/` | Lab ZIPs / PDF extracts (gitignored) |
| `*.zip` | Archives (gitignored) |

### E. Build outputs / IDE caches (ZIP **exclude**)

| Path | Role |
|------|------|
| `x64/`, `Debug/`, `Release/`, `.vs/` | Build / IDE |
| `*.user`, `*.pdb`, `*.ilk`, logs | Machine-local |

## Proposed docs folder (later reorganization)

Keep developing under `docs/` for now. When the team freezes for submission, optional layout:

```
docs/
  submit/          # short README + CONTROLS + THIRD_PARTY_NOTICES (copied into ZIP)
  team/            # INTERFACES, ARCHITECTURE, TEAM_*, STATUS, CHECKLISTS
  members/         # AHMED_*, YOUSEF_*, … handoffs / code guides
  internal/        # SUBMISSION_PACKAGING, PUBLICATION_SAFETY, AI notes
```

Do **not** move files until Ahmed coordinates a freeze with the whole team.

## Allowlist packaging approach

Prefer an explicit allowlist script (future) that copies only:

1. Solution + vcxproj + filters  
2. `src/` (all project sources)  
3. `shaders/`  
4. `README.md`, `docs/THIRD_PARTY_NOTICES.md`, `docs/CONTROLS.md`  
5. `scripts/setup_deps.ps1`, `third_party/README.md`  
6. Approved `assets/` entries from `ASSET_REGISTRY.md`  
7. Academic disclosure text if the course requires it (add when known)

Then exclude by policy: `AGENTS.md`, `CLAUDE.md`, `.cursor/`, member handoff guides, status/checklists, `_reference/`, build trees.

## Licensing / attribution

- Preserve `docs/THIRD_PARTY_NOTICES.md` and university/Lab template comments in `shader.h`, `model.h`, `mesh.h`, `camera.h`, `stb_image*`, `glad.c`.
- Do not redistribute Lab 4 binaries in public remotes without clearance (`PUBLICATION_SAFETY.md`).
- Smoke backpack is not a final hospital asset.

## LNK4098

Documented temporary CRT mismatch (glfw MSVCRT vs Debug `/MDd`). App still links and runs.
