// TEMPORARY screenshot script (Claude verification) — delete before commit.
#pragma warning(disable: 4996)
#include <cstdio>
#include <cstdlib>
#include <cstring>
static void dbgSaveBmp(const char* name, int w, int h)
{
    if (w <= 0 || h <= 0) { std::cout << "[dbg] window minimized, no shot " << name << std::endl; return; }
    std::vector<unsigned char> px(static_cast<size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, w, h, GL_BGR, GL_UNSIGNED_BYTE, px.data());
    const int rowSize = (w * 3 + 3) & ~3;
    std::string path = std::string("_shots/") + name + ".bmp";
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    unsigned char hdr[54] = { 'B','M' };
    auto put32 = [&](int off, unsigned int v) { for (int i = 0; i < 4; ++i) hdr[off + i] = (v >> (8 * i)) & 255; };
    put32(2, 54 + rowSize * h); put32(10, 54); put32(14, 40); put32(18, w); put32(22, h);
    hdr[26] = 1; hdr[28] = 24; put32(34, rowSize * h);
    std::fwrite(hdr, 1, 54, f);
    std::vector<unsigned char> row(rowSize, 0);
    for (int y = 0; y < h; ++y) { std::memcpy(row.data(), &px[static_cast<size_t>(y) * w * 3], w * 3); std::fwrite(row.data(), 1, rowSize, f); }
    std::fclose(f);
}
static int g_dbgStep = 0;
static float g_clock = 0.0f;
static void dbgScript(GLFWwindow* window, int w, int h)
{
    if (!std::getenv("AVENGERS_SHOTS")) return;
    if (glfwGetWindowAttrib(window, GLFW_ICONIFIED)) glfwRestoreWindow(window);
    static int frames = 0; if (++frames < 30) return;
    g_clock += std::fmin(g_app.deltaTime, 0.1f);
    InteractionState& in = g_app.interaction;
    switch (g_dbgStep) {
    case 0: Input::switchScene(g_app, SceneId::Scene2); g_app.cameraView = CameraViewMode::PerspectiveThirdPerson;
            g_app.player.position = glm::vec3(-1.15f, 0.0f, 2.9f); g_app.player.yawDeg = 90.0f;
            if (g_clock > 0.8f) { dbgSaveBmp("0_paper_on_cart", w, h); Interaction::tryStart(g_app, SceneSystem::activeScene().info); ++g_dbgStep; } break;
    case 1: if (in.holding) { dbgSaveBmp("1_paper_held", w, h); glfwSetWindowShouldClose(window, true); ++g_dbgStep; } break;
    }
}
