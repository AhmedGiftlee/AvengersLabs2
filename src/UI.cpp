#include "UI.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "shader.h"

namespace {
    std::unique_ptr<Shader> s_shader;
    unsigned int s_vao = 0;
    unsigned int s_vbo = 0;
    unsigned int s_fontTex = 0;
    bool s_ready = false;
    bool s_mouseWasDown = false;

    // Vertex buffer size (Yousef: raised from 4096 so the cart paper notes fit).
    const int kMaxUiVertices = 16384;

    // Narrow threshold: below this, use 2x2 so all four buttons stay on-screen.
    const float kNarrowWidth = 520.0f;

    struct UiVertex {
        float x, y;
        float u, v;
        float r, g, b, a;
    };

    bool isPerspectiveHighlighted(CameraViewMode mode)
    {
        return mode == CameraViewMode::PerspectiveFirstPerson
            || mode == CameraViewMode::PerspectiveThirdPerson;
    }

    bool buttonActive(CameraButtonId id, CameraViewMode mode)
    {
        switch (id) {
        case CameraButtonId::Top: return mode == CameraViewMode::Top;
        case CameraButtonId::Front: return mode == CameraViewMode::Front;
        case CameraButtonId::Side: return mode == CameraViewMode::Side;
        case CameraButtonId::Perspective: return isPerspectiveHighlighted(mode);
        }
        return false;
    }

    void pushQuad(std::vector<UiVertex>& verts,
                  float x0, float y0, float x1, float y1,
                  float u0, float v0, float u1, float v1,
                  float r, float g, float b, float alpha)
    {
        verts.push_back({ x0, y0, u0, v0, r, g, b, alpha });
        verts.push_back({ x1, y0, u1, v0, r, g, b, alpha });
        verts.push_back({ x1, y1, u1, v1, r, g, b, alpha });
        verts.push_back({ x0, y0, u0, v0, r, g, b, alpha });
        verts.push_back({ x1, y1, u1, v1, r, g, b, alpha });
        verts.push_back({ x0, y1, u0, v1, r, g, b, alpha });
    }

    void pushSolid(std::vector<UiVertex>& verts,
                   float x0, float y0, float x1, float y1,
                   float r, float g, float b, float alpha)
    {
        pushQuad(verts, x0, y0, x1, y1, 0.0f, 0.0f, 0.0f, 0.0f, r, g, b, alpha);
    }

    const int kGlyphW = 5;
    const int kGlyphH = 7;
    const int kAtlasCols = 16;
    const int kAtlasRows = 3;
    const int kCell = 8;
    // Full A-Z / 0-9 so interaction messages (phone, monitor) can be written.
    // [UI] Characters the pixel font can draw (add a glyph in lookupGlyph to add a character).
    const char* kAtlasChars = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ|:/-.!,?'";

    using Glyph = unsigned char[7];

    bool lookupGlyph(char character, Glyph& out)
    {
        auto set = [&](unsigned char r0, unsigned char r1, unsigned char r2,
                       unsigned char r3, unsigned char r4, unsigned char r5, unsigned char r6) {
            out[0]=r0; out[1]=r1; out[2]=r2; out[3]=r3; out[4]=r4; out[5]=r5; out[6]=r6;
        };
        switch (character) {
        case ' ': set(0,0,0,0,0,0,0); return true;
        case '0': set(0x0E,0x11,0x13,0x15,0x19,0x11,0x0E); return true;
        case '1': set(0x04,0x0C,0x04,0x04,0x04,0x04,0x0E); return true;
        case '2': set(0x0E,0x11,0x01,0x06,0x08,0x10,0x1F); return true;
        case '3': set(0x0E,0x11,0x01,0x06,0x01,0x11,0x0E); return true;
        case '4': set(0x02,0x06,0x0A,0x12,0x1F,0x02,0x02); return true;
        case '5': set(0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E); return true;
        case '6': set(0x06,0x08,0x10,0x1E,0x11,0x11,0x0E); return true;
        case '7': set(0x1F,0x01,0x02,0x04,0x08,0x08,0x08); return true;
        case '8': set(0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E); return true;
        case '9': set(0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C); return true;
        case 'A': set(0x0E,0x11,0x11,0x1F,0x11,0x11,0x11); return true;
        case 'B': set(0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E); return true;
        case 'C': set(0x0E,0x11,0x10,0x10,0x10,0x11,0x0E); return true;
        case 'D': set(0x1E,0x11,0x11,0x11,0x11,0x11,0x1E); return true;
        case 'E': set(0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F); return true;
        case 'F': set(0x1F,0x10,0x10,0x1E,0x10,0x10,0x10); return true;
        case 'G': set(0x0E,0x11,0x10,0x17,0x11,0x11,0x0F); return true;
        case 'H': set(0x11,0x11,0x11,0x1F,0x11,0x11,0x11); return true;
        case 'I': set(0x0E,0x04,0x04,0x04,0x04,0x04,0x0E); return true;
        case 'J': set(0x07,0x02,0x02,0x02,0x02,0x12,0x0C); return true;
        case 'K': set(0x11,0x12,0x14,0x18,0x14,0x12,0x11); return true;
        case 'L': set(0x10,0x10,0x10,0x10,0x10,0x10,0x1F); return true;
        case 'M': set(0x11,0x1B,0x15,0x15,0x11,0x11,0x11); return true;
        case 'N': set(0x11,0x19,0x15,0x13,0x11,0x11,0x11); return true;
        case 'O': set(0x0E,0x11,0x11,0x11,0x11,0x11,0x0E); return true;
        case 'P': set(0x1E,0x11,0x11,0x1E,0x10,0x10,0x10); return true;
        case 'Q': set(0x0E,0x11,0x11,0x11,0x15,0x12,0x0D); return true;
        case 'R': set(0x1E,0x11,0x11,0x1E,0x14,0x12,0x11); return true;
        case 'S': set(0x0E,0x11,0x10,0x0E,0x01,0x11,0x0E); return true;
        case 'T': set(0x1F,0x04,0x04,0x04,0x04,0x04,0x04); return true;
        case 'U': set(0x11,0x11,0x11,0x11,0x11,0x11,0x0E); return true;
        case 'V': set(0x11,0x11,0x11,0x11,0x11,0x0A,0x04); return true;
        case 'W': set(0x11,0x11,0x11,0x15,0x15,0x15,0x0A); return true;
        case 'X': set(0x11,0x11,0x0A,0x04,0x0A,0x11,0x11); return true;
        case 'Y': set(0x11,0x11,0x0A,0x04,0x04,0x04,0x04); return true;
        case 'Z': set(0x1F,0x01,0x02,0x04,0x08,0x10,0x1F); return true;
        case '|': set(0x04,0x04,0x04,0x04,0x04,0x04,0x04); return true;
        case ':': set(0x00,0x04,0x04,0x00,0x04,0x04,0x00); return true;
        case '/': set(0x01,0x02,0x02,0x04,0x08,0x08,0x10); return true;
        case '-': set(0x00,0x00,0x00,0x1F,0x00,0x00,0x00); return true;
        case '.': set(0x00,0x00,0x00,0x00,0x00,0x0C,0x0C); return true;
        case '!': set(0x04,0x04,0x04,0x04,0x04,0x00,0x04); return true;
        case ',': set(0x00,0x00,0x00,0x00,0x0C,0x04,0x08); return true;
        case '?': set(0x0E,0x11,0x01,0x02,0x04,0x00,0x04); return true;
        case '\'': set(0x04,0x04,0x08,0x00,0x00,0x00,0x00); return true;
        default: set(0,0,0,0,0,0,0); return false;
        }
    }

    int atlasIndexFor(char character)
    {
        if (character >= 'a' && character <= 'z')
            character = static_cast<char>(character - 32);
        for (int i = 0; kAtlasChars[i]; ++i)
            if (kAtlasChars[i] == character)
                return i;
        return 0;
    }

    void buildFontAtlas()
    {
        const int texW = kAtlasCols * kCell;
        const int texH = kAtlasRows * kCell;
        std::vector<unsigned char> pixels(static_cast<size_t>(texW * texH), 0);

        for (int i = 0; kAtlasChars[i]; ++i) {
            Glyph glyph{};
            lookupGlyph(kAtlasChars[i], glyph);
            const int col = i % kAtlasCols;
            const int row = i / kAtlasCols;
            const int cellX = col * kCell;
            const int cellY = row * kCell;
            for (int glyphRow = 0; glyphRow < kGlyphH; ++glyphRow) {
                for (int glyphColumn = 0; glyphColumn < kGlyphW; ++glyphColumn) {
                    if (glyph[glyphRow] & (1 << (kGlyphW - 1 - glyphColumn))) {
                        const int pixelY = cellY + (kGlyphH - 1 - glyphRow);
                        pixels[static_cast<size_t>(pixelY * texW + (cellX + glyphColumn))] = 255;
                    }
                }
            }
        }

        glGenTextures(1, &s_fontTex);
        glBindTexture(GL_TEXTURE_2D, s_fontTex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        // Save/restore unpack alignment so later texture loads keep the previous pack state.
        GLint unpackAlignWas = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpackAlignWas);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, texW, texH, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
        glPixelStorei(GL_UNPACK_ALIGNMENT, unpackAlignWas);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    float textWidth(const char* text, float scale)
    {
        const float charWidth = static_cast<float>(kGlyphW) * scale;
        int length = static_cast<int>(std::strlen(text));
        if (length <= 0) return 0.0f;
        return length * charWidth + (length - 1) * scale;
    }

    void pushText(std::vector<UiVertex>& verts, float x, float y, float scale,
                  const char* text, float r, float g, float b, float alpha)
    {
        const float charWidth = static_cast<float>(kGlyphW) * scale;
        const float charHeight = static_cast<float>(kGlyphH) * scale;
        const float atlasW = static_cast<float>(kAtlasCols * kCell);
        const float atlasH = static_cast<float>(kAtlasRows * kCell);
        float cursor = x;
        for (const char* letter = text; *letter; ++letter) {
            const int idx = atlasIndexFor(*letter);
            const int col = idx % kAtlasCols;
            const int row = idx / kAtlasCols;
            const float u0 = (col * kCell) / atlasW;
            const float v0 = (row * kCell) / atlasH;
            const float u1 = (col * kCell + kGlyphW) / atlasW;
            const float v1 = (row * kCell + kGlyphH) / atlasH;
            pushQuad(verts, cursor, y, cursor + charWidth, y + charHeight, u0, v0, u1, v1, r, g, b, alpha);
            cursor += charWidth + scale;
        }
    }

    // Label scale that fits inside the button width with a little padding.
    float labelScaleForWidth(const char* label, float btnW)
    {
        float scale = 2.0f;
        while (scale > 1.0f && textWidth(label, scale) + 8.0f > btnW)
            scale -= 0.25f;
        if (textWidth(label, scale) + 4.0f > btnW)
            scale = 1.0f;
        return scale;
    }

    // One line of text in the bottom panel (text, size, colour).
    struct PanelLine {
        std::string text;
        float scale;
        float r, g, b;
    };

    // [UI] [INTERACT] The text panel at the bottom of the screen: the prompt, the phone dial, the 911
    // call, HELP ME PLEASE and the hints. To change a message, its colour or its size, edit the
    // lines.push_back calls.
    void pushInteractionPanel(std::vector<UiVertex>& solids, std::vector<UiVertex>& glyphs,
                              const AppState& state, int framebufferWidth)
    {
        const InteractionState& interaction = state.interaction;
        std::vector<PanelLine> lines;
        // Lama el player odam object yenfa3 yet3amal ma3ah: "PRESS E TO INTERACT WITH ..."
        if (!interaction.active && !interaction.prompt.empty())
            lines.push_back({ interaction.prompt, 2.5f, 1.0f, 0.95f, 0.75f });
        if (interaction.activeType == AnimationType::PhonePickup && !interaction.releasing) {
            lines.push_back({ "PHONE", 2.0f, 0.75f, 0.75f, 0.80f });
            // Law lessa mafeesh arqam, bn2ool lel player yekteb rakam
            const std::string number = interaction.phoneDigits.empty()
                ? "DIAL A NUMBER" : interaction.phoneDigits;
            lines.push_back({ number, 4.0f, 1.0f, 1.0f, 1.0f });
            if (state.scare.stage == 1) {
                // 911 call (Yousef scare): el player mayenfa3sh ye2fel wa2t el call
                lines.push_back({ "CALLING...", 3.0f, 0.85f, 0.85f, 0.85f });
            } else {
                if (interaction.phoneCallBlocked)
                    lines.push_back({ "PHONE IS BLOCKED NOW", 3.0f, 1.0f, 0.25f, 0.25f });
                lines.push_back({ "0-9 DIAL | ENTER CALL | BACKSPACE DELETE | E HANG UP",
                                  2.0f, 0.70f, 0.80f, 0.90f });
            }
        } else if (interaction.activeType == AnimationType::MonitorPower && interaction.holding) {
            lines.push_back({ "PRESS E TO TURN THE MONITOR OFF", 2.0f, 0.85f, 0.90f, 0.95f });
        } else if (interaction.activeType == AnimationType::HauntedPhone && !interaction.releasing) {
            // El kalam el a7mar byenbed (flicker) 3ashan yeb2a mor3eb aktar
            const float flicker = 0.6f + 0.4f * static_cast<float>(std::fabs(std::sin(glfwGetTime() * 7.0)));
            lines.push_back({ "HELP ME PLEASE", 5.0f, flicker, 0.05f, 0.05f });
            lines.push_back({ "PRESS E TO HANG UP", 2.0f, 0.70f, 0.70f, 0.75f });
        } else if (interaction.activeType == AnimationType::DrawerOpen && interaction.holding) {
            lines.push_back({ "PRESS E TO CLOSE THE DRAWER", 2.0f, 0.85f, 0.90f, 0.95f });
        } else if (interaction.activeType == AnimationType::PaperPickup && interaction.holding) {
            // El notes maktooba 3ala el wara2a nafsaha (texture) — hena bas el hint
            lines.push_back({ "PRESS E TO PUT THE PAPER BACK", 2.0f, 0.85f, 0.90f, 0.95f });
        }
        if (lines.empty())
            return;

        // Law el window daye2, nesa3'ar el text 3ashan yeb2a gowa el shasha
        const float maxWidth = static_cast<float>(framebufferWidth) - 48.0f;
        float panelW = 0.0f;
        float panelH = 0.0f;
        for (PanelLine& line : lines) {
            while (line.scale > 1.0f && textWidth(line.text.c_str(), line.scale) > maxWidth)
                line.scale -= 0.5f;
            panelW = std::max(panelW, textWidth(line.text.c_str(), line.scale));
            panelH += static_cast<float>(kGlyphH) * line.scale + 10.0f;
        }
        panelW += 32.0f;
        panelH += 14.0f;

        const float x0 = (static_cast<float>(framebufferWidth) - panelW) * 0.5f;
        const float y0 = 50.0f;
        pushSolid(solids, x0, y0, x0 + panelW, y0 + panelH, 0.03f, 0.03f, 0.05f, 0.85f);
        pushSolid(solids, x0, y0 + panelH - 2.0f, x0 + panelW, y0 + panelH, 0.6f, 0.1f, 0.1f, 1.0f);

        // First line at the top of the panel, each line centered.
        float y = y0 + panelH - 12.0f;
        for (const PanelLine& line : lines) {
            const float lineHeight = static_cast<float>(kGlyphH) * line.scale;
            y -= lineHeight;
            const float lineWidth = textWidth(line.text.c_str(), line.scale);
            const float lineX = x0 + (panelW - lineWidth) * 0.5f;
            pushText(glyphs, lineX, y, line.scale, line.text.c_str(),
                     line.r, line.g, line.b, 1.0f);
            y -= 10.0f;
        }
    }

    // Delete UI GL objects safely (also used on partial init failure).
    void destroyResources()
    {
        if (s_vbo) {
            glDeleteBuffers(1, &s_vbo);
            s_vbo = 0;
        }
        if (s_vao) {
            glDeleteVertexArrays(1, &s_vao);
            s_vao = 0;
        }
        if (s_fontTex) {
            glDeleteTextures(1, &s_fontTex);
            s_fontTex = 0;
        }
        // University Shader wrapper does not delete its program — UI owns cleanup once.
        if (s_shader) {
            if (s_shader->ID != 0) {
                glDeleteProgram(s_shader->ID);
                s_shader->ID = 0; // avoid double-delete if a destructor is added later
            }
            s_shader.reset();
        }
        s_ready = false;
    }
}

namespace UI {

// [UI] [CAMERA] Size + position of the 4 view buttons (one row, or 2x2 on narrow windows).
void computeCameraButtonLayout(int framebufferWidth, int framebufferHeight,
                               UiButtonRect out[4])
{
    // Safe empty layout when minimized / invalid framebuffer.
    for (int i = 0; i < 4; ++i)
        out[i] = UiButtonRect{};

    if (framebufferWidth <= 0 || framebufferHeight <= 0)
        return;

    const float fbW = static_cast<float>(framebufferWidth);
    const float fbH = static_cast<float>(framebufferHeight);
    const float margin = std::min(12.0f, fbW * 0.04f);
    const float gap = std::min(8.0f, fbW * 0.02f);
    const float btnH = std::min(36.0f, std::max(22.0f, fbH * 0.05f));

    static const CameraButtonId ids[4] = {
        CameraButtonId::Top, CameraButtonId::Front,
        CameraButtonId::Side, CameraButtonId::Perspective
    };
    static const char* labels[4] = { "F1 TOP", "F2 FRONT", "F3 SIDE", "F4 PERS" };

    // Law el window daye2 awi, bn7ot el buttons 2x2 3ashan kolhom yebanou
    const bool useGrid2x2 = fbW < kNarrowWidth;

    if (!useGrid2x2) {
        // One row at normal sizes — width fills available space (no hard min that overflows).
        const float available = fbW - margin * 2.0f - gap * 3.0f;
        float btnW = available / 4.0f;
        btnW = std::min(160.0f, btnW);
        // If max-cap left unused space, still keep buttons left-aligned within margin.
        const float topY = fbH - margin - btnH;
        float x = margin;
        for (int i = 0; i < 4; ++i) {
            out[i] = { x, topY, btnW, btnH, ids[i], labels[i] };
            x += btnW + gap;
        }
    } else {
        // Two-by-two: F1 F2 on top row, F3 F4 below.
        const float availableW = fbW - margin * 2.0f - gap;
        const float btnW = availableW / 2.0f;
        const float topRowY = fbH - margin - btnH;
        const float botRowY = topRowY - gap - btnH;
        out[0] = { margin, topRowY, btnW, btnH, ids[0], labels[0] };
        out[1] = { margin + btnW + gap, topRowY, btnW, btnH, ids[1], labels[1] };
        out[2] = { margin, botRowY, btnW, btnH, ids[2], labels[2] };
        out[3] = { margin + btnW + gap, botRowY, btnW, btnH, ids[3], labels[3] };
    }
}

bool glyphRows(char character, unsigned char rows[7])
{
    Glyph glyph{};
    const bool found = lookupGlyph(character, glyph);
    for (int i = 0; i < 7; ++i)
        rows[i] = glyph[i];
    return found;
}

bool init()
{
    destroyResources();

    s_shader = std::make_unique<Shader>("shaders/ui.vert", "shaders/ui.frag");
    if (!s_shader || s_shader->ID == 0 || !s_shader->isLinked()) {
        destroyResources();
        return false;
    }

    buildFontAtlas();
    if (s_fontTex == 0) {
        destroyResources();
        return false;
    }

    glGenVertexArrays(1, &s_vao);
    glGenBuffers(1, &s_vbo);
    if (s_vao == 0 || s_vbo == 0) {
        destroyResources();
        return false;
    }

    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(UiVertex) * kMaxUiVertices, nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), (void*)offsetof(UiVertex, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(UiVertex), (void*)offsetof(UiVertex, u));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(UiVertex), (void*)offsetof(UiVertex, r));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    s_ready = true;
    return true;
}

void shutdown()
{
    destroyResources();
}

// [UI] [CAMERA] Mouse click on a view button = same as F1-F4.
void processMouse(GLFWwindow* window, AppState& state, int framebufferWidth, int framebufferHeight)
{
    if (!window || framebufferWidth <= 0 || framebufferHeight <= 0)
        return;

    const bool down = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    const bool edge = down && !s_mouseWasDown;
    s_mouseWasDown = down;
    if (!edge)
        return;

    double mouseX = 0.0, mouseY = 0.0;
    glfwGetCursorPos(window, &mouseX, &mouseY);
    int winW = 0, winH = 0;
    glfwGetWindowSize(window, &winW, &winH);
    if (winW <= 0 || winH <= 0)
        return;

    // Window → framebuffer (DPI). Same layout helper as draw — hitboxes match rects.
    const float fbx = static_cast<float>(mouseX)
        * (static_cast<float>(framebufferWidth) / static_cast<float>(winW));
    const float fby = static_cast<float>(framebufferHeight)
        - static_cast<float>(mouseY)
        * (static_cast<float>(framebufferHeight) / static_cast<float>(winH));

    UiButtonRect buttons[4];
    computeCameraButtonLayout(framebufferWidth, framebufferHeight, buttons);
    for (const UiButtonRect& button : buttons) {
        if (fbx >= button.x && fbx <= button.x + button.w && fby >= button.y && fby <= button.y + button.h) {
            CameraController::applyCameraButton(state, button.id);
            break;
        }
    }
}

// [UI] Draws the 2D overlay on top of the 3D scene: the 4 view buttons, the status line
// (scene / camera / horror) and the text panel.
void draw(const AppState& state, int framebufferWidth, int framebufferHeight)
{
    if (!s_ready || !s_shader || framebufferWidth <= 0 || framebufferHeight <= 0)
        return;

    UiButtonRect buttons[4];
    computeCameraButtonLayout(framebufferWidth, framebufferHeight, buttons);

    std::vector<UiVertex> solids;
    std::vector<UiVertex> glyphs;
    solids.reserve(256);
    glyphs.reserve(512);

    for (const UiButtonRect& button : buttons) {
        const bool active = buttonActive(button.id, state.cameraView);
        if (active)
            pushSolid(solids, button.x, button.y, button.x + button.w, button.y + button.h, 0.20f, 0.45f, 0.75f, 0.92f);
        else
            pushSolid(solids, button.x, button.y, button.x + button.w, button.y + button.h, 0.08f, 0.08f, 0.12f, 0.78f);

        const float borderThickness = std::min(2.0f, button.h * 0.08f);
        const float borderRed = active ? 0.85f : 0.35f;
        const float borderGreen = active ? 0.95f : 0.40f;
        const float borderBlue = active ? 1.00f : 0.50f;
        pushSolid(solids, button.x, button.y, button.x + button.w, button.y + borderThickness, borderRed, borderGreen, borderBlue, 1.0f);
        pushSolid(solids, button.x, button.y + button.h - borderThickness, button.x + button.w, button.y + button.h, borderRed, borderGreen, borderBlue, 1.0f);
        pushSolid(solids, button.x, button.y, button.x + borderThickness, button.y + button.h, borderRed, borderGreen, borderBlue, 1.0f);
        pushSolid(solids, button.x + button.w - borderThickness, button.y, button.x + button.w, button.y + button.h, borderRed, borderGreen, borderBlue, 1.0f);

        const float scale = labelScaleForWidth(button.label, button.w);
        const float labelWidth = textWidth(button.label, scale);
        const float labelHeight = static_cast<float>(kGlyphH) * scale;
        const float labelX = button.x + (button.w - labelWidth) * 0.5f;
        const float labelY = button.y + (button.h - labelHeight) * 0.5f;
        pushText(glyphs, labelX, labelY, scale, button.label, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    // Optional status — shrink/hide if it would crowd a tiny window.
    if (framebufferHeight >= 120) {
        const char* sceneLabel = (state.activeScene == SceneId::Scene2) ? "SCENE 2" : "SCENE 1";
        const char* perspLabel =
            (state.cameraView == CameraViewMode::PerspectiveFirstPerson) ? "FP" :
            (state.cameraView == CameraViewMode::PerspectiveThirdPerson) ? "TP" : "FIXED";
        const char* horrorLabel = state.horrorEnabled ? "HORROR ON" : "HORROR OFF";
        std::string line = std::string(sceneLabel) + " | " + perspLabel + " | " + horrorLabel;
        const float stScale = (framebufferWidth < 400) ? 1.0f : 2.0f;
        const float stW = textWidth(line.c_str(), stScale) + 16.0f;
        pushSolid(solids, 12.0f, 10.0f, 12.0f + stW, 10.0f + 14.0f + stScale * 4.0f,
                  0.05f, 0.05f, 0.08f, 0.65f);
        pushText(glyphs, 20.0f, 14.0f, stScale, line.c_str(), 0.85f, 0.90f, 0.95f, 1.0f);
    }

    if ((state.interaction.active || !state.interaction.prompt.empty()) && framebufferHeight >= 200)
        pushInteractionPanel(solids, glyphs, state, framebufferWidth);

    // Save every OpenGL setting the overlay changes, so the 3D drawing is not affected next frame.
    GLboolean depthWas = GL_FALSE;
    glGetBooleanv(GL_DEPTH_TEST, &depthWas);
    GLboolean blendWas = GL_FALSE;
    glGetBooleanv(GL_BLEND, &blendWas);
    GLint blendSrcRgb = 0, blendDstRgb = 0, blendSrcAlpha = 0, blendDstAlpha = 0;
    glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrcRgb);
    glGetIntegerv(GL_BLEND_DST_RGB, &blendDstRgb);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha);
    GLint progWas = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &progWas);
    GLint vaoWas = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vaoWas);
    GLint arrayBufWas = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &arrayBufWas);
    GLint activeTexWas = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexWas);
    glActiveTexture(GL_TEXTURE0);
    GLint tex0Was = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &tex0Was);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    const glm::mat4 proj = glm::ortho(0.0f, static_cast<float>(framebufferWidth),
                                     0.0f, static_cast<float>(framebufferHeight),
                                     -1.0f, 1.0f);
    s_shader->use();
    s_shader->setMat4("uProjection", proj);
    glBindVertexArray(s_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_vbo);

    auto uploadDraw = [&](const std::vector<UiVertex>& verts, int useTex) {
        if (verts.empty() || verts.size() > static_cast<size_t>(kMaxUiVertices)) return;
        glBufferSubData(GL_ARRAY_BUFFER, 0,
                        static_cast<GLsizeiptr>(verts.size() * sizeof(UiVertex)), verts.data());
        s_shader->setInt("uUseTexture", useTex);
        if (useTex) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, s_fontTex);
            s_shader->setInt("uFont", 0);
        }
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts.size()));
    };

    uploadDraw(solids, 0);
    uploadDraw(glyphs, 1);

    // Put the saved OpenGL settings back.
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex0Was);
    glActiveTexture(activeTexWas);
    glBindBuffer(GL_ARRAY_BUFFER, arrayBufWas);
    glBindVertexArray(vaoWas);
    glUseProgram(progWas);
    glBlendFuncSeparate(blendSrcRgb, blendDstRgb, blendSrcAlpha, blendDstAlpha);
    if (blendWas) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (depthWas) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
}

} // namespace UI
