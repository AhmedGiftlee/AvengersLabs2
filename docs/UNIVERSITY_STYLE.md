# University coding style (Lab 4 & Lab 5)

## Lab 4 — model loading (foundation)

Inspected from `_reference/DMET502 - Lab 4 Template - 3D models (Other).zip` and Lab 4 manual PDF.

### Patterns to preserve

- `Shader ourShader("model.vert", "model.frag");` — **file-path constructor**
- `Model ourModel("models/backpack/backpack.obj");`
- `ourShader.use();` then `setMat4("projection"|"view"|"model", ...)`
- `ourModel.Draw(ourShader);`
- `Camera` with yaw/pitch, `GetViewMatrix()`, `ProcessKeyboard(..., deltaTime)`
- `Vertex { Position, Normal, TexCoords }`, `Texture { id, type, path }`
- `Mesh::Draw` binds `material.texture_diffuseN` / `material.texture_specularN`
- GLFW callbacks + `processInput` + `deltaTime`
- OpenGL **4.3 core**, GLSL `#version 430 core`
- Assimp load flags: `Triangulate | FlipUVs | GenNormals`

### Lab 4 pitfalls (verified)

| Issue | Evidence | Foundation fix |
|-------|----------|----------------|
| `model.frag` declared `texture_diffuse1` while Mesh sets `material.texture_diffuse1` | `mesh.h` vs original `model.frag` | `shaders/model.frag` uses `struct Material { sampler2D texture_diffuse1; }` |
| `STB_IMAGE_IMPLEMENTATION` inside `model.h` | `model.h` | Moved to `src/stb_image_impl.cpp` |
| E key used for vertical DOWN | `main.cpp` Lab 4 | E reserved for interaction |
| Debug links `assimp;glfw3;unit.lib`, Release linked differently | `Template.vcxproj` | Both configs: `assimp-vc143-mt.lib;glfw3.lib;opengl32.lib` (no `unit.lib`) |
| Assimp DLL only under template `x64/Debug` | zip listing | `third_party/bin` + post-build copy |
| vcpkg.json + bundled Assimp coexist | zip | **Bundled only** — see `third_party/README.md` |
| Node transforms baked during import | `model.h` | Static assets can use their authored scene transforms |
| Directory split used only `'/'` | `model.h` | Also accept `'\\'` |
| Failed texture still returned empty GL texture | `TextureFromFile` | Magenta 1×1 fallback (does **not** satisfy textured requirement) |

## Lab 5 — lighting

Inspected from Lab 5 manual PDF and `6_multiple_lights.cpp`.

### Patterns to preserve

- Phong ambient + diffuse + specular
- `CalcDirLight` / `CalcPointLight` / `CalcSpotLight`
- Normal matrix: `mat3(transpose(inverse(model))) * aNormal`
- Point attenuation: `1.0 / (Kc + Kl*d + Kq*d²)`
- Spot soft edge with inner/outer cutoff cosines
- `viewPos` from the **rendering** camera each frame

### Lab 5 pitfalls (verified)

| Issue | Evidence | Team approach |
|-------|----------|---------------|
| `Shader(const char* vsSrc, const char* fsSrc)` string ctor | `lab5/shader.h` | Keep Lab 4 **file-based** Shader; put GLSL in `shaders/*.vert/*.frag` |
| Materials use `material.diffuse` / `material.specular` | `6_multiple_lights.cpp` | Reconcile to Mesh names: `material.texture_diffuse1` / `material.texture_specular1` in `shaders/lighting.frag` |
| Absolute instructor path in vcxproj | `C:\Users\nermin.ezzy\...` | Never copy into our project |
| Every example has its own `main` | Lab 5 sources | Do **not** compile Lab 5 examples into the game |
| Inline shader strings | Lab 5 cpps | Adapted into file-based lighting shaders |

## Franco comment examples (student-written logic)

```cpp
// Hena bn7seb el distance ben el player wel object
float dist = glm::length(objectPos - playerPos);

// Law el player b3eed, el interaction mesh hat7sal
if (dist > object.interactionRange) return;

// Hena bn3mel reset lel object ba3d el animation
Animation::restoreObject(object);

// deltaTime 3ashan el movement mayet8ayarsh ma3 el FPS
position += velocity * deltaTime;
```

## Permitted simplifications

- Simple structs / free functions over heavy class hierarchies
- One spotlight + one point + one directional (Lab 5 demo used 4 points — not required)
- Orthographic fixed views without a full editor camera tool
- Keyboard-only UI activation
- Static OBJ + MTL + external diffuse textures
