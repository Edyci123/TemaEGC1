#include "tema/tema_vis2D.h"

#include <cmath>
#include <iostream>
#include <vector>

#include <glm/gtc/constants.hpp>

#include "tema/object2D.h"
#include "tema/transform2D.h"

using namespace std;
using namespace tema;

namespace
{
    Mesh *CreateTriangle(const std::string &name, glm::vec3 color)
    {
        std::vector<VertexFormat> vertices = {
            VertexFormat(glm::vec3(0, 1, 0), color),
            VertexFormat(glm::vec3(-0.7f, -1, 0), color),
            VertexFormat(glm::vec3(0.7f, -1, 0), color)};

        std::vector<unsigned int> indices = {0, 1, 2};

        Mesh *triangle = new Mesh(name);
        triangle->InitFromData(vertices, indices);
        return triangle;
    }

    Mesh *CreateSemiCircle(const std::string &name, glm::vec3 color, int segments = 24)
    {
        std::vector<VertexFormat> vertices;
        std::vector<unsigned int> indices;

        vertices.emplace_back(glm::vec3(0, 0, 0), color);

        for (int i = 0; i <= segments; ++i)
        {
            float angle = glm::pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
            vertices.emplace_back(glm::vec3(std::cos(angle), std::sin(angle), 0), color);
        }

        for (size_t i = 1; i + 1 < vertices.size(); ++i)
        {
            indices.push_back(0);
            indices.push_back(static_cast<unsigned int>(i));
            indices.push_back(static_cast<unsigned int>(i + 1));
        }

        Mesh *semicircle = new Mesh(name);
        semicircle->SetDrawMode(GL_TRIANGLES);
        semicircle->InitFromData(vertices, indices);
        return semicircle;
    }
} // namespace

TemaVis2D::TemaVis2D()
{
}

TemaVis2D::~TemaVis2D()
{
}

void TemaVis2D::Init()
{
    auto camera = GetSceneCamera();
    glm::ivec2 fbRes = window->GetResolution(true);  // framebuffer size
    float scale = window->props.scaleFactor > 0 ? window->props.scaleFactor : 1.0f;
    glm::ivec2 logicalRes = glm::ivec2(fbRes.x / scale, fbRes.y / scale);

    camera->SetOrthographic(0, (float)logicalRes.x, 0, (float)logicalRes.y, 0.01f, 400);
    camera->SetPosition(glm::vec3(0, 0, 50));
    camera->SetRotation(glm::vec3(0, 0, 0));
    camera->Update();
    GetCameraInput()->SetActive(false);

    // Total area we want to draw (palette + main area)
    layout.totalWidth = static_cast<float>(logicalRes.x);
    layout.totalHeight = static_cast<float>(logicalRes.y);
    layout.origin = glm::vec2(0.0f, 0.0f);

    // Palette
    layout.paletteOrigin = glm::vec2(layout.margin, layout.margin);
    layout.paletteHeight = layout.totalHeight - layout.margin * 2.0f;
    layout.slotHeight = layout.paletteHeight / 4.0f;

    // Main area after palette
    float mainX = layout.paletteOrigin.x + layout.paletteWidth + layout.margin;
    float mainWidth = layout.totalWidth - mainX - layout.margin;

    // Top bar placement and width
    layout.topBarOrigin = glm::vec2(mainX + layout.margin, layout.totalHeight - layout.topBarHeight - layout.margin);
    float barWidth = mainWidth - layout.margin * 2.0f;

    // Available space for grid below the top bar
    float gridAvailHeight = layout.topBarOrigin.y - layout.margin * 2.0f;
    float gridAvailWidth = mainWidth - layout.margin * 2.0f;
    float fitted = std::min(gridAvailWidth / layout.cols, gridAvailHeight / layout.rows);
    layout.cellSize = std::max(6.0f, fitted * 0.98f);

    layout.gridWidth = layout.cols * layout.cellSize;
    layout.gridHeight = layout.rows * layout.cellSize;

    // Center grid in the available area
    float gridOffsetX = (gridAvailWidth - layout.gridWidth) * 0.5f;
    float gridOffsetY = (gridAvailHeight - layout.gridHeight) * 0.5f;
    layout.gridOrigin = glm::vec2(mainX + layout.margin + gridOffsetX, layout.margin + gridOffsetY);

    InitMeshes();
}

void TemaVis2D::InitMeshes()
{
    glm::vec3 origin = glm::vec3(0, 0, 0);

    AddMeshToList(object2D::CreateSquare("square_black", origin, 1, glm::vec3(0, 0, 0), true));
    AddMeshToList(object2D::CreateSquare("square_dark", origin, 1, glm::vec3(0.08f, 0.08f, 0.1f), true));
    AddMeshToList(object2D::CreateSquare("square_blue", origin, 1, glm::vec3(0.32f, 0.56f, 1.0f), true));
    AddMeshToList(object2D::CreateSquare("square_darkblue", origin, 1, glm::vec3(0.1f, 0.12f, 0.35f), true));
    AddMeshToList(object2D::CreateSquare("square_green", origin, 1, glm::vec3(0.12f, 0.76f, 0.0f), true));
    AddMeshToList(object2D::CreateSquare("square_grey", origin, 1, glm::vec3(0.7f, 0.7f, 0.7f), true));
    AddMeshToList(object2D::CreateSquare("square_lightgrey", origin, 1, glm::vec3(0.85f, 0.85f, 0.85f), true));
    AddMeshToList(object2D::CreateSquare("square_midgrey", origin, 1, glm::vec3(0.35f, 0.35f, 0.35f), true));
    AddMeshToList(object2D::CreateSquare("square_outline_red", origin, 1, glm::vec3(0.5f, 0.05f, 0.05f), false));
    AddMeshToList(object2D::CreateSquare("square_outline_blue", origin, 1, glm::vec3(0.08f, 0.08f, 0.4f), false));
    AddMeshToList(object2D::CreateSquare("square_outline_dark", origin, 1, glm::vec3(0.15f, 0.15f, 0.2f), false));
    AddMeshToList(object2D::CreateSquare("square_orange", origin, 1, glm::vec3(0.95f, 0.54f, 0.0f), true));
    AddMeshToList(object2D::CreateSquare("square_darkorange", origin, 1, glm::vec3(0.9f, 0.35f, 0.0f), true));

    AddMeshToList(CreateTriangle("triangle_fire", glm::vec3(0.9f, 0.35f, 0.0f)));
    AddMeshToList(CreateTriangle("triangle_black", glm::vec3(0.0f, 0.0f, 0.0f)));
    AddMeshToList(CreateSemiCircle("semicircle_beige", glm::vec3(0.86f, 0.82f, 0.65f)));
}

void TemaVis2D::FrameStart()
{
    glm::ivec2 fbRes = window->GetResolution(true);
    glViewport(0, 0, fbRes.x, fbRes.y);
    glDisable(GL_DEPTH_TEST);  // 2D overlay, draw order controlled manually
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void TemaVis2D::Update(float deltaTimeSeconds)
{
    DrawEditor();
}

void TemaVis2D::FrameEnd()
{
}

void TemaVis2D::DrawEditor()
{
    // Outer container flush with window
    glm::vec2 outerSize(layout.totalWidth, layout.totalHeight);
    DrawRect("square_black", layout.origin, outerSize);
    DrawRect("square_outline_red", layout.origin, outerSize);

    DrawPalette();
    DrawTopBar();
    DrawGrid();
}

void TemaVis2D::DrawRect(const std::string &meshName, const glm::vec2 &pos, const glm::vec2 &size)
{
    modelMatrix = glm::mat3(1);
    modelMatrix *= transform2D::Translate(pos.x, pos.y);
    modelMatrix *= transform2D::Scale(size.x, size.y);
    RenderMesh2D(meshes.at(meshName), shaders["VertexColor"], modelMatrix);
}

void TemaVis2D::DrawPalette()
{
    glm::vec2 panelSize(layout.paletteWidth, layout.paletteHeight);
    DrawRect("square_dark", layout.paletteOrigin, panelSize);
    DrawRect("square_outline_red", layout.paletteOrigin, panelSize);

    for (int i = 0; i < 4; ++i)
    {
        float y = layout.paletteHeight - layout.slotHeight * static_cast<float>(i + 1);
        glm::vec2 slotPos(layout.paletteOrigin.x, layout.paletteOrigin.y + y);
        glm::vec2 slotSize(layout.paletteWidth, layout.slotHeight);
        DrawRect("square_outline_red", slotPos, slotSize);
    }

    float centerX = layout.paletteOrigin.x + layout.paletteWidth / 2.0f;
    float slotMidOffset = layout.slotHeight / 2.0f;

    // Bumper icon (top)
    {
        float yCenter = layout.paletteHeight - slotMidOffset;
        glm::vec2 basePos(centerX - 25.0f, yCenter - 35.0f);
        DrawRect("square_lightgrey", basePos, glm::vec2(50, 50));
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(centerX, yCenter + 20.0f);
        modelMatrix *= transform2D::Scale(60.0f, 30.0f);
        RenderMesh2D(meshes["semicircle_beige"], shaders["VertexColor"], modelMatrix);
    }

    // Cannon icon
    {
        float yCenter = layout.paletteHeight - slotMidOffset - layout.slotHeight;
        DrawRect("square_midgrey", glm::vec2(centerX - 15.0f, yCenter - 50.0f), glm::vec2(30, 70));
        DrawRect("square_lightgrey", glm::vec2(centerX - 20.0f, yCenter - 70.0f), glm::vec2(40, 25));
        DrawRect("square_lightgrey", glm::vec2(centerX - 10.0f, yCenter + 20.0f), glm::vec2(20, 30));
    }

    // Engine icon
    {
        float yCenter = layout.paletteHeight - slotMidOffset - layout.slotHeight * 2.0f;
        DrawRect("square_orange", glm::vec2(centerX - 20.0f, yCenter - 20.0f), glm::vec2(40, 40));
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(centerX, yCenter - 45.0f);
        modelMatrix *= transform2D::Scale(15.0f, 15.0f);
        RenderMesh2D(meshes["triangle_fire"], shaders["VertexColor"], modelMatrix);
    }

    // Solid block icon
    {
        float yCenter = layout.paletteHeight - slotMidOffset - layout.slotHeight * 3.0f;
        DrawRect("square_grey", glm::vec2(centerX - 20.0f, yCenter - 20.0f), glm::vec2(40, 40));
    }
}

void TemaVis2D::DrawTopBar()
{
    glm::vec2 barSize(layout.gridWidth, layout.topBarHeight);
    DrawRect("square_black", layout.topBarOrigin, barSize);
    DrawRect("square_outline_red", layout.topBarOrigin, barSize);

    int regularBlocks = 10;
    int totalBlocks = regularBlocks + 1; // last is the button
    float barWidth = layout.gridWidth;
    float padding = std::max(4.0f, barWidth * 0.02f);
    float blockSize = (barWidth - padding * (totalBlocks + 1)) / totalBlocks;
    float y = layout.topBarOrigin.y + (layout.topBarHeight - blockSize) / 2.0f;

    // Regular green blocks
    for (int i = 0; i < regularBlocks; ++i)
    {
        float x = layout.topBarOrigin.x + padding + i * (blockSize + padding);
        DrawRect("square_green", glm::vec2(x, y), glm::vec2(blockSize, blockSize));
    }

    // Start button (right aligned) with green block + notch
    float buttonSize = blockSize;
    float buttonX = layout.topBarOrigin.x + padding + regularBlocks * (blockSize + padding);
    glm::vec2 buttonPos(buttonX, y);
    DrawRect("square_green", buttonPos, glm::vec2(buttonSize, buttonSize));

    // Cut-out notch triangle on the right side (pointing left)
    modelMatrix = glm::mat3(1);
    modelMatrix *= transform2D::Translate(buttonPos.x + buttonSize * 0.95f, buttonPos.y + buttonSize * 0.5f);
    modelMatrix *= transform2D::Rotate(-glm::half_pi<float>());
    modelMatrix *= transform2D::Scale(buttonSize * 0.5f, buttonSize * 0.5f);
    RenderMesh2D(meshes["triangle_black"], shaders["VertexColor"], modelMatrix);
}

void TemaVis2D::DrawGrid()
{
    DrawRect("square_black", layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight));
    DrawRect("square_outline_blue", layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight));

    float padding = std::max(1.0f, layout.cellSize * 0.08f);
    float cellRenderSize = layout.cellSize - padding;

    for (int r = 0; r < layout.rows; ++r)
    {
        for (int c = 0; c < layout.cols; ++c)
        {
            float x = layout.gridOrigin.x + c * layout.cellSize + padding * 0.5f;
            float y = layout.gridOrigin.y + r * layout.cellSize + padding * 0.5f;
            DrawRect("square_blue", glm::vec2(x, y), glm::vec2(cellRenderSize, cellRenderSize));
        }
    }

    // Highlighted sample block in the middle to hint at placement
    int midRow = layout.rows / 2;
    int midCol = layout.cols / 2;
    float hx = layout.gridOrigin.x + midCol * layout.cellSize + padding * 0.5f;
    float hy = layout.gridOrigin.y + midRow * layout.cellSize + padding * 0.5f;
    DrawRect("square_darkblue", glm::vec2(hx, hy), glm::vec2(cellRenderSize, cellRenderSize));

    // Outer subtle frame like the sample (thin blue) with a bit of spacing
    DrawRect("square_outline_blue", layout.gridOrigin - glm::vec2(layout.margin * 0.15f),
             glm::vec2(layout.gridWidth + layout.margin * 0.3f, layout.gridHeight + layout.margin * 0.3f));
}

void TemaVis2D::OnInputUpdate(float deltaTime, int mods)
{
}

void TemaVis2D::OnKeyPress(int key, int mods)
{
}

void TemaVis2D::OnKeyRelease(int key, int mods)
{
}

void TemaVis2D::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
}

void TemaVis2D::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
}

void TemaVis2D::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}

void TemaVis2D::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}
