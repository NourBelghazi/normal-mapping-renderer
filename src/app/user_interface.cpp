#include "app/user_interface.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <stdexcept>

namespace app {
namespace {

constexpr float kFullTurn = 6.2831853F;
constexpr float kRadiansPerPixel = 0.006F;
// Distance multiplier for one notch of the mouse wheel.
constexpr float kZoomPerNotch = 0.9F;
constexpr float kMaxReliefStrength = 3.0F;
constexpr float kMaxLightHeight = 8.0F;
constexpr float kMaxLightIntensity = 80.0F;

constexpr ImVec2 kPanelPosition = {16.0F, 16.0F};
constexpr float kHandleWidth = 16.0F;
constexpr float kHandleRadius = 9.0F;
constexpr float kLineThickness = 2.0F;
constexpr float kLabelMargin = 16.0F;
constexpr ImU32 kHandleColor = IM_COL32(255, 255, 255, 230);

// In the order of renderer::SurfaceView.
constexpr std::array<const char*, 5> kViewNames = {"Lit", "Normals", "Tangents", "Bitangents",
                                                   "UVs"};

// ImGui picks its colors for a target without sRGB encoding. Ours encodes, so they must be
// linear. Approximating the curve with a power is enough for an interface.
void convertStyleToLinearColors() {
    constexpr float displayGamma = 2.2F;
    for (ImVec4& color : ImGui::GetStyle().Colors) {
        color.x = std::pow(color.x, displayGamma);
        color.y = std::pow(color.y, displayGamma);
        color.z = std::pow(color.z, displayGamma);
    }
}

void drawViewControls(renderer::ViewSettings& view) {
    int selectedView = static_cast<int>(view.surfaceView);
    if (ImGui::Combo("View", &selectedView, kViewNames.data(),
                     static_cast<int>(kViewNames.size()))) {
        view.surfaceView = static_cast<renderer::SurfaceView>(selectedView);
    }
    ImGui::SliderFloat("Relief", &view.reliefStrength, 0.0F, kMaxReliefStrength, "%.2f");
}

void drawLightControls(scene::OrbitingLight& light, bool& isMoving) {
    ImGui::SeparatorText("Light");
    ImGui::Checkbox("Moving", &isMoving);
    ImGui::SliderAngle("Angle", &light.azimuth, 0.0F);
    ImGui::SliderFloat("Height", &light.height, 0.0F, kMaxLightHeight, "%.1f");
    ImGui::SliderFloat("Intensity", &light.intensity, 0.0F, kMaxLightIntensity, "%.0f");
}

void drawStatistics(const FrameStatistics& statistics) {
    ImGui::SeparatorText("GPU");
    ImGui::Text("%s", statistics.gpuName.c_str());
    ImGui::Text("%u x %u: %.3f ms", statistics.resolution.width, statistics.resolution.height,
                statistics.gpuMilliseconds);
}

void drawPanel(Controls& controls, scene::OrbitingLight& light, const FrameStatistics& statistics) {
    ImGui::SetNextWindowPos(kPanelPosition, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Normal mapping", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        drawViewControls(controls.view);
        drawLightControls(light, controls.isLightMoving);
        drawStatistics(statistics);
        ImGui::TextDisabled("Drag to orbit, scroll to zoom");
    }
    ImGui::End();
}

void drawSplitLabels(ImDrawList& drawList, float lineX, float bottom) {
    constexpr const char* offLabel = "Normal mapping off";
    const float y = bottom - kLabelMargin - ImGui::GetTextLineHeight();
    const float offWidth = ImGui::CalcTextSize(offLabel).x;
    drawList.AddText({lineX - kLabelMargin - offWidth, y}, kHandleColor, offLabel);
    drawList.AddText({lineX + kLabelMargin, y}, kHandleColor, "Normal mapping on");
}

void drawSplitLine(float lineX, float height) {
    ImDrawList& drawList = *ImGui::GetBackgroundDrawList();
    drawList.AddLine({lineX, 0.0F}, {lineX, height}, kHandleColor, kLineThickness);
    drawList.AddCircleFilled({lineX, height / 2.0F}, kHandleRadius, kHandleColor);
    drawSplitLabels(drawList, lineX, height);
}

void updateSplitButton(float& splitPosition, const ImVec2& screen) {
    ImGui::InvisibleButton("Handle", {kHandleWidth, screen.y});
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    }
    if (ImGui::IsItemActive()) {
        splitPosition = std::clamp(ImGui::GetIO().MousePos.x / screen.x, 0.0F, 1.0F);
    }
}

// An invisible window over the split line catches the mouse before the camera does.
void drawSplitHandle(float& splitPosition) {
    constexpr ImGuiWindowFlags invisible =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
    const ImVec2 screen = ImGui::GetIO().DisplaySize;
    const float lineX = splitPosition * screen.x;
    ImGui::SetNextWindowPos({lineX - kHandleWidth / 2.0F, 0.0F});
    ImGui::SetNextWindowSize({kHandleWidth, screen.y});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0.0F, 0.0F});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowMinSize, {1.0F, 1.0F});
    ImGui::Begin("Split", nullptr, invisible);
    updateSplitButton(splitPosition, screen);
    ImGui::End();
    ImGui::PopStyleVar(2);
    drawSplitLine(lineX, screen.y);
}

void moveCamera(scene::OrbitCamera& camera) {
    const ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureMouse) {
        return;
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 0.0F)) {
        camera.rotate(-io.MouseDelta.x * kRadiansPerPixel, io.MouseDelta.y * kRadiansPerPixel);
    }
    camera.zoom(std::pow(kZoomPerNotch, io.MouseWheel));
}

void moveLight(scene::OrbitingLight& light) {
    constexpr float secondsPerTurn = 12.0F;
    const float angle = ImGui::GetIO().DeltaTime * kFullTurn / secondsPerTurn;
    light.azimuth = std::fmod(light.azimuth + angle, kFullTurn);
}

} // namespace

UserInterface::Context::Context() {
    ImGui::CreateContext();
    // Do not write an imgui.ini file in the current directory.
    ImGui::GetIO().IniFilename = nullptr;
    convertStyleToLinearColors();
}

UserInterface::Context::~Context() {
    ImGui::DestroyContext();
}

UserInterface::WindowBackend::WindowBackend(HWND window) {
    if (!ImGui_ImplWin32_Init(window)) {
        throw std::runtime_error("Initialize the Win32 backend of ImGui failed");
    }
}

UserInterface::WindowBackend::~WindowBackend() {
    ImGui_ImplWin32_Shutdown();
}

UserInterface::UserInterface(HWND window, const gpu::Device& device, const gpu::CommandQueue& queue)
    : windowBackend_(window), gpuBackend_(device, queue) {
    // Keep the panel readable on high-DPI screens.
    const float scale = ImGui_ImplWin32_GetDpiScaleForHwnd(window);
    ImGui::GetStyle().ScaleAllSizes(scale);
    ImGui::GetStyle().FontScaleDpi = scale;
}

void UserInterface::update(Controls& controls, scene::Scene& scene,
                           const FrameStatistics& statistics) {
    gpuBackend_.beginFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    drawSplitHandle(controls.view.splitPosition);
    drawPanel(controls, scene.light, statistics);
    moveCamera(scene.camera);
    if (controls.isLightMoving) {
        moveLight(scene.light);
    }
    ImGui::Render();
}

} // namespace app
