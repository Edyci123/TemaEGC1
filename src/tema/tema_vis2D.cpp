#include "tema/tema_vis2D.h"

#include <cmath>
#include <iostream>
#include <map>
#include <set>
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
    pongGame = new Pong();
    isPlaying = false;
}

TemaVis2D::~TemaVis2D()
{
    delete pongGame;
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

    // Precompute interactive regions
    ui.slotSize = glm::vec2(layout.paletteWidth, layout.slotHeight);
    for (int i = 0; i < 4; ++i)
    {
        float y = layout.paletteHeight - layout.slotHeight * static_cast<float>(i + 1);
        ui.slotPos[i] = glm::vec2(layout.paletteOrigin.x, layout.paletteOrigin.y + y);
    }

    int regularBlocks = 10;
    int totalBlocks = regularBlocks + 1; // last is the button
    float barWidthButtons = layout.gridWidth;
    float padding = std::max(4.0f, barWidthButtons * 0.02f);
    float blockSize = (barWidthButtons - padding * (totalBlocks + 1)) / totalBlocks;
    float y = layout.topBarOrigin.y + (layout.topBarHeight - blockSize) / 2.0f;
    float buttonX = layout.topBarOrigin.x + padding + regularBlocks * (blockSize + padding);
    ui.startButtonPos = glm::vec2(buttonX, y);
    ui.startButtonSize = glm::vec2(blockSize, blockSize);

    gridCells.assign(layout.rows * layout.cols, 0);
    componentIds.assign(layout.rows * layout.cols, 0);
    nextComponentId = 1;
    vehicleValid = false;
    dirtyValidity = true;

    InitMeshes();
    
    // Init Pong
    pongGame->SetWindow(window);
    pongGame->Init();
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
    AddMeshToList(CreateTriangle("triangle_white", glm::vec3(1.0f, 1.0f, 1.0f)));
    AddMeshToList(CreateTriangle("triangle_grey", glm::vec3(0.5f, 0.5f, 0.5f)));
    AddMeshToList(CreateSemiCircle("semicircle_beige", glm::vec3(0.86f, 0.82f, 0.65f)));
}

void TemaVis2D::FrameStart()
{
    if (isPlaying)
    {
        pongGame->FrameStart();
    }
    
    // If playing, Pong handles clear.
    // If not playing, we handle clear.
    
    if (!isPlaying)
    {
        glm::ivec2 fbRes = window->GetResolution(true);
        glViewport(0, 0, fbRes.x, fbRes.y);
        glDisable(GL_DEPTH_TEST);  // 2D overlay, draw order controlled manually
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }
}

void TemaVis2D::Update(float deltaTimeSeconds)
{
    if (isPlaying)
    {
        pongGame->Update(deltaTimeSeconds);
        return;
    }

    if (dirtyValidity)
    {
        RecomputeValidity();
    }

    DrawEditor();
}

void TemaVis2D::FrameEnd()
{
    if (isPlaying)
    {
        pongGame->FrameEnd();
    }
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
    DrawGhost();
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

    int maxBlocks = 10;
    int placedBlocks = CountPlacedBlocks();
    int remainingBlocks = maxBlocks - placedBlocks;
    
    int totalBlocks = maxBlocks + 1; // last is the button
    float barWidth = layout.gridWidth;
    float padding = std::max(4.0f, barWidth * 0.02f);
    float blockSize = (barWidth - padding * (totalBlocks + 1)) / totalBlocks;
    float y = layout.topBarOrigin.y + (layout.topBarHeight - blockSize) / 2.0f;

    // Green blocks showing remaining capacity
    for (int i = 0; i < maxBlocks; ++i)
    {
        float x = layout.topBarOrigin.x + padding + i * (blockSize + padding);
        if (i < remainingBlocks)
        {
        DrawRect("square_green", glm::vec2(x, y), glm::vec2(blockSize, blockSize));
        }
        else
        {
            // Show used slots as dark/empty
            DrawRect("square_dark", glm::vec2(x, y), glm::vec2(blockSize, blockSize));
        }
    }

    // Start/Play button (11th block position)
    float buttonSize = blockSize;
    float buttonX = layout.topBarOrigin.x + padding + maxBlocks * (blockSize + padding);
    glm::vec2 buttonPos(buttonX, y);
    
    // Draw button background - green when valid, red when invalid
    if (vehicleValid)
    {
        // Valid: Green background with white play triangle
        DrawRect("square_green", buttonPos, glm::vec2(buttonSize, buttonSize));
    modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(buttonPos.x + buttonSize * 0.5f, buttonPos.y + buttonSize * 0.5f);
        modelMatrix *= transform2D::Rotate(-glm::half_pi<float>());  // Point right
        modelMatrix *= transform2D::Scale(buttonSize * 0.35f, buttonSize * 0.35f);
        RenderMesh2D(meshes["triangle_white"], shaders["VertexColor"], modelMatrix);
    }
    else
    {
        // Invalid: Dark background with red outline and grey play triangle
        DrawRect("square_dark", buttonPos, glm::vec2(buttonSize, buttonSize));
        DrawRect("square_outline_red", buttonPos, glm::vec2(buttonSize, buttonSize));
        // Show grey/disabled play triangle
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(buttonPos.x + buttonSize * 0.5f, buttonPos.y + buttonSize * 0.5f);
        modelMatrix *= transform2D::Rotate(-glm::half_pi<float>());  // Point right
        modelMatrix *= transform2D::Scale(buttonSize * 0.35f, buttonSize * 0.35f);
        RenderMesh2D(meshes["triangle_grey"], shaders["VertexColor"], modelMatrix);
    }
}

void TemaVis2D::DrawGrid()
{
    DrawRect("square_black", layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight));
    DrawRect("square_outline_blue", layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight));

    float padding = std::max(1.0f, layout.cellSize * 0.08f);
    float cellRenderSize = layout.cellSize - padding;

    // First pass: Draw blue background for all cells
    for (int r = 0; r < layout.rows; ++r)
    {
        for (int c = 0; c < layout.cols; ++c)
        {
            float x = layout.gridOrigin.x + c * layout.cellSize + padding * 0.5f;
            float y = layout.gridOrigin.y + r * layout.cellSize + padding * 0.5f;

            int val = gridCells.empty() ? 0 : gridCells[r * layout.cols + c];
            
            // Only draw blue background for empty cells
            if (val == 0)
            {
                DrawRect("square_blue", glm::vec2(x, y), glm::vec2(cellRenderSize, cellRenderSize));
            }
        }
    }

    // Second pass: Draw blocks on top
    for (int r = 0; r < layout.rows; ++r)
    {
        for (int c = 0; c < layout.cols; ++c)
        {
            float x = layout.gridOrigin.x + c * layout.cellSize + padding * 0.5f;
            float y = layout.gridOrigin.y + r * layout.cellSize + padding * 0.5f;

            int cellIndex = r * layout.cols + c;
            int val = gridCells.empty() ? 0 : gridCells[cellIndex];
            int compId = componentIds.empty() ? 0 : componentIds[cellIndex];
            
            if (val > 0 && compId > 0)
            {
                Tool tool = static_cast<Tool>(val);
                bool shouldDraw = false;
                
                // Determine if this is the anchor cell for the block (using componentId, not tool value)
                switch (tool)
                {
                case Tool::Block:
                case Tool::Engine:
                    // Always draw for 1x1 blocks
                    shouldDraw = true;
                    break;
                    
                case Tool::Cannon:
                    // Draw only at the base (bottommost) cell
                    // Check if there's no same COMPONENT below (not just same tool)
                    if (r == 0 || componentIds[(r - 1) * layout.cols + c] != compId)
                    {
                        shouldDraw = true;
                    }
                    break;
                    
                case Tool::Bumper:
                    // Draw only at the center base cell
                    // Check if this is the base row (has same COMPONENT above, not just same tool)
                    if (r + 1 < layout.rows && componentIds[(r + 1) * layout.cols + c] == compId)
                    {
                        // This is the base cell (has bumper component above)
                        shouldDraw = true;
                    }
                    break;
                    
                default:
                    break;
                }
                
                if (shouldDraw)
                {
                    DrawBlock(tool, glm::vec2(x, y), cellRenderSize);
                }
            }
        }
    }

    // Outer subtle frame like the sample (thin blue) with a bit of spacing
    DrawRect("square_outline_blue", layout.gridOrigin - glm::vec2(layout.margin * 0.15f),
             glm::vec2(layout.gridWidth + layout.margin * 0.3f, layout.gridHeight + layout.margin * 0.3f));
}

void TemaVis2D::OnInputUpdate(float deltaTime, int mods)
{
    if (isPlaying)
    {
        pongGame->OnInputUpdate(deltaTime, mods);
    }
}

void TemaVis2D::OnKeyPress(int key, int mods)
{
    if (isPlaying)
    {
        pongGame->OnKeyPress(key, mods);
    }
}

void TemaVis2D::OnKeyRelease(int key, int mods)
{
    if (isPlaying)
    {
        pongGame->OnKeyRelease(key, mods);
    }
}

void TemaVis2D::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (isPlaying)
    {
        pongGame->OnMouseMove(mouseX, mouseY, deltaX, deltaY);
        return;
    }

    (void)deltaX;
    (void)deltaY;
    cursorLogical = ScreenToLogical(mouseX, mouseY);

    if (leftHeld && dragTool == Tool::None && selectedTool != Tool::None)
    {
        // If holding and we have a tool selected, show ghost even without starting in palette
        dragTool = selectedTool;
        isDragging = true;
    }
}

void TemaVis2D::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    if (isPlaying)
    {
        pongGame->OnMouseBtnPress(mouseX, mouseY, button, mods);
        return;
    }

    (void)mods;
    glm::vec2 p = ScreenToLogical(mouseX, mouseY);
    cursorLogical = p;

    if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        leftHeld = true;
        
        // Log click position and button
        std::cout << "Mouse Click at: " << p.x << ", " << p.y 
                  << " Button: " << (button == GLFW_MOUSE_BUTTON_LEFT ? "LEFT" : "RIGHT") << std::endl;

        for (int i = 0; i < 4; ++i)
        {
            if (IsInside(ui.slotPos[i], ui.slotSize, p))
            {
                dragTool = static_cast<Tool>(i + 1);
                isDragging = true;
                selectedTool = dragTool;
                return;
            }
        }

        bool insideButton = IsInside(ui.startButtonPos, ui.startButtonSize, p);
        if (insideButton)
        {
             std::cout << "Clicked inside Play Button. Vehicle Valid: " << (vehicleValid ? "YES" : "NO") 
                       << " Button Type: " << (button == GLFW_MOUSE_BUTTON_LEFT ? "LEFT" : "RIGHT") << std::endl;
        }

        if (insideButton && vehicleValid)
        {
            std::cout << "Starting Pong Game!" << std::endl;
            // Start Game!
            isPlaying = true;
            // Re-init pong to reset state if needed
            // pongGame->Init(); // Init might reload meshes, maybe just Reset?
            // pongGame->Init() is safe to call multiple times usually, but let's check.
            // Pong::Init loads meshes. We shouldn't reload meshes if they are already loaded.
            // But Pong::Init clears meshes list? No, it calls InitMeshes which adds to list.
            // If we call Init again, we might duplicate meshes.
            // Better to just reset game state.
            // But Pong doesn't have a public ResetGame method exposed in header (only private ResetBall).
            // Actually, Pong::Init calls InitMeshes.
            // Let's assume for now we just switch.
            // Ideally we should add a Reset() method to Pong.
            return;
        }

        if (button == GLFW_MOUSE_BUTTON_RIGHT && IsInside(layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight), p))
        {
            int c = static_cast<int>((p.x - layout.gridOrigin.x) / layout.cellSize);
            int r = static_cast<int>((p.y - layout.gridOrigin.y) / layout.cellSize);
            if (r >= 0 && r < layout.rows && c >= 0 && c < layout.cols)
            {
                int cellValue = gridCells[r * layout.cols + c];
                if (cellValue > 0)
                {
                    RemoveBlockAt(r, c);
                    return;
                }
            }
        }

        if (selectedTool != Tool::None)
        {
            dragTool = selectedTool;
            isDragging = true;
        }
    }
}

void TemaVis2D::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    if (isPlaying)
    {
        pongGame->OnMouseBtnRelease(mouseX, mouseY, button, mods);
        return;
    }

    (void)mods;
    glm::vec2 p = ScreenToLogical(mouseX, mouseY);
    cursorLogical = p;

    if ((button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT) && isDragging)
    {
        if (dragTool != Tool::None && IsInside(layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight), p))
        {
            int c = static_cast<int>((p.x - layout.gridOrigin.x) / layout.cellSize);
            int r = static_cast<int>((p.y - layout.gridOrigin.y) / layout.cellSize);
            if (r >= 0 && r < layout.rows && c >= 0 && c < layout.cols)
            {
                if (CanPlaceBlock(dragTool, r, c))
                {
                    PlaceBlock(dragTool, r, c);
                }
            }
        }
        isDragging = false;
        dragTool = Tool::None;
        leftHeld = false;
    }
    else if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        leftHeld = false;
        dragTool = Tool::None;
        isDragging = false;
    }
}

void TemaVis2D::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
    (void)mouseX;
    (void)mouseY;
    (void)offsetX;
    (void)offsetY;
}

bool TemaVis2D::IsInside(const glm::vec2 &pos, const glm::vec2 &size, const glm::vec2 &p) const
{
    return p.x >= pos.x && p.x <= pos.x + size.x && p.y >= pos.y && p.y <= pos.y + size.y;
}

glm::vec2 TemaVis2D::ScreenToLogical(int mouseX, int mouseY) const
{
    // Convert from top-left origin (input) to bottom-left origin (scene logical space)
    glm::ivec2 logicalRes = window->GetResolution(); // logical size
    float lx = static_cast<float>(mouseX);
    float ly = static_cast<float>(logicalRes.y) - static_cast<float>(mouseY);
    return glm::vec2(lx, ly);
}

void TemaVis2D::DrawGhost()
{
    if (!isDragging || dragTool == Tool::None)
    {
        return;
    }

    float padding = std::max(1.0f, layout.cellSize * 0.08f);
    float cellRenderSize = layout.cellSize - padding;

    // If cursor is inside the grid, snap to grid cell
    if (IsInside(layout.gridOrigin, glm::vec2(layout.gridWidth, layout.gridHeight), cursorLogical))
    {
    int c = static_cast<int>((cursorLogical.x - layout.gridOrigin.x) / layout.cellSize);
    int r = static_cast<int>((cursorLogical.y - layout.gridOrigin.y) / layout.cellSize);
    if (r >= 0 && r < layout.rows && c >= 0 && c < layout.cols)
    {
        float x = layout.gridOrigin.x + c * layout.cellSize + padding * 0.5f;
        float y = layout.gridOrigin.y + r * layout.cellSize + padding * 0.5f;
            
            bool canPlace = CanPlaceBlock(dragTool, r, c);
            
            if (canPlace)
            {
                // Draw semi-transparent preview of all cells this block will occupy
                auto cells = GetBlockCells(dragTool, r, c);
                for (const auto& [cr, cc] : cells)
                {
                    if (cr >= 0 && cr < layout.rows && cc >= 0 && cc < layout.cols)
                    {
                        float cx = layout.gridOrigin.x + cc * layout.cellSize + padding * 0.5f;
                        float cy = layout.gridOrigin.y + cr * layout.cellSize + padding * 0.5f;
                        DrawRect("square_darkblue", glm::vec2(cx, cy), glm::vec2(cellRenderSize, cellRenderSize));
                    }
                }
                // Draw the actual block at anchor position
                DrawBlock(dragTool, glm::vec2(x, y), cellRenderSize);
            }
            else
            {
                // Draw red outline on all cells that are blocking placement
                auto cells = GetBlockCells(dragTool, r, c);
                for (const auto& [cr, cc] : cells)
                {
                    if (cr >= 0 && cr < layout.rows && cc >= 0 && cc < layout.cols)
                    {
                        float cx = layout.gridOrigin.x + cc * layout.cellSize + padding * 0.5f;
                        float cy = layout.gridOrigin.y + cr * layout.cellSize + padding * 0.5f;
                        DrawRect("square_outline_red", glm::vec2(cx, cy), glm::vec2(cellRenderSize, cellRenderSize));
                    }
                }
            }
        }
    }
    else
    {
        // Block follows cursor freely when outside grid
        float blockSize = layout.cellSize * 0.8f;
        glm::vec2 blockPos = cursorLogical - glm::vec2(blockSize * 0.5f, blockSize * 0.5f);
        DrawBlock(dragTool, blockPos, blockSize);
    }
}

void TemaVis2D::DrawBlock(Tool tool, const glm::vec2 &pos, float size)
{
    switch (tool)
    {
    case Tool::Bumper:
        // Base square (1x1)
        DrawRect("square_lightgrey", pos, glm::vec2(size, size));
        // Semicircle on top (3 columns x 1 row means it extends beyond)
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(pos.x + size * 0.5f, pos.y + size);
        modelMatrix *= transform2D::Scale(size * 1.5f, size * 0.5f);
        RenderMesh2D(meshes["semicircle_beige"], shaders["VertexColor"], modelMatrix);
        break;

    case Tool::Cannon:
        // Base square + semicircle (bottom part - 1x1)
        DrawRect("square_lightgrey", pos, glm::vec2(size, size));
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(pos.x + size * 0.5f, pos.y + size * 0.5f);
        modelMatrix *= transform2D::Scale(size * 0.6f, size * 0.3f);
        RenderMesh2D(meshes["semicircle_beige"], shaders["VertexColor"], modelMatrix);
        // Gun barrel (2 rows x 1 column, extending upward)
        DrawRect("square_midgrey", glm::vec2(pos.x + size * 0.35f, pos.y + size), glm::vec2(size * 0.3f, size * 1.5f));
        break;

    case Tool::Engine:
        // Base square (1x1)
        DrawRect("square_orange", pos, glm::vec2(size, size));
        // Flame at bottom (extending downward)
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(pos.x + size * 0.5f, pos.y);
        modelMatrix *= transform2D::Rotate(glm::pi<float>());
        modelMatrix *= transform2D::Scale(size * 0.4f, size * 0.4f);
        RenderMesh2D(meshes["triangle_fire"], shaders["VertexColor"], modelMatrix);
        break;

    case Tool::Block:
        // Simple solid block
        DrawRect("square_grey", pos, glm::vec2(size, size));
        break;

    default:
        break;
    }
}

std::string TemaVis2D::MeshForTool(int val) const
{
    switch (static_cast<Tool>(val))
    {
    case Tool::Bumper:
        return "square_darkorange";
    case Tool::Cannon:
        return "square_midgrey";
    case Tool::Engine:
        return "square_green";
    case Tool::Block:
        return "square_darkblue";
    default:
        return "square_darkblue";
    }
}

int TemaVis2D::CountPlacedBlocks() const
{
    // Count unique component IDs (not total occupied cells)
    std::set<int> uniqueComponents;
    for (int compId : componentIds)
    {
        if (compId > 0)
        {
            uniqueComponents.insert(compId);
        }
    }
    return static_cast<int>(uniqueComponents.size());
}

std::vector<std::pair<int, int>> TemaVis2D::GetBlockCells(Tool tool, int row, int col) const
{
    std::vector<std::pair<int, int>> cells;
    
    switch (tool)
    {
    case Tool::Block:
        // Solid block: 1×1
        cells.emplace_back(row, col);
        break;
        
    case Tool::Cannon:
        // Cannon: 3 rows × 1 column (extends upward)
        // Base cell + 2 cells above
        cells.emplace_back(row, col);      // base
        cells.emplace_back(row + 1, col);  // middle
        cells.emplace_back(row + 2, col);  // top (gun barrel)
        break;
        
    case Tool::Engine:
        // Engine: 1×1 (flame extends below but doesn't occupy a cell)
        cells.emplace_back(row, col);
        break;
        
    case Tool::Bumper:
        // Bumper: 1×1 base + semicircle on top spanning 3 columns
        cells.emplace_back(row, col);          // base
        cells.emplace_back(row + 1, col - 1);  // left of semicircle
        cells.emplace_back(row + 1, col);      // center of semicircle
        cells.emplace_back(row + 1, col + 1);  // right of semicircle
        break;
        
    default:
        break;
    }
    
    return cells;
}

bool TemaVis2D::CanPlaceBlock(Tool tool, int row, int col) const
{
    // Check if we've reached the limit
    if (CountPlacedBlocks() >= 10)
    {
        return false;
    }
    
    auto cells = GetBlockCells(tool, row, col);
    
    // Check if all cells are within bounds and empty
    for (const auto& [r, c] : cells)
    {
        if (r < 0 || r >= layout.rows || c < 0 || c >= layout.cols)
        {
            return false;  // Out of bounds
        }
        
        if (gridCells[r * layout.cols + c] > 0)
        {
            return false;  // Cell already occupied
        }
    }
    
    return true;
}

void TemaVis2D::PlaceBlock(Tool tool, int row, int col)
{
    auto cells = GetBlockCells(tool, row, col);
    int componentId = nextComponentId++;
    
    for (const auto& [r, c] : cells)
    {
        if (r >= 0 && r < layout.rows && c >= 0 && c < layout.cols)
        {
            int idx = r * layout.cols + c;
            gridCells[idx] = static_cast<int>(tool);
            componentIds[idx] = componentId;
        }
    }
    
    MarkDirty();
}

void TemaVis2D::RemoveBlockAt(int row, int col)
{
    if (row < 0 || row >= layout.rows || col < 0 || col >= layout.cols)
    {
        return;
    }
    
    int cellIndex = row * layout.cols + col;
    int componentId = componentIds[cellIndex];
    
    if (componentId == 0)
    {
        return;
    }
    
    for (int i = 0; i < static_cast<int>(componentIds.size()); ++i)
    {
        if (componentIds[i] == componentId)
        {
            gridCells[i] = 0;
            componentIds[i] = 0;
        }
    }
    
    MarkDirty();
}

void TemaVis2D::MarkDirty()
{
    dirtyValidity = true;
}

// Validate placement rules
void TemaVis2D::RecomputeValidity()
{
    dirtyValidity = false;

    int rows = layout.rows;
    int cols = layout.cols;
    std::vector<std::pair<int, int>> occupiedCells;  // All occupied cells
    std::vector<std::pair<int, int>> engines;
    std::vector<std::pair<int, int>> cannons;
    std::vector<std::pair<int, int>> bumpers;
    std::set<int> seenComponents;
    std::vector<std::pair<int, int>> componentBaseCells;  // Only base cells for connectivity

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            int v = gridCells[r * cols + c];
            if (v > 0)
            {
                occupiedCells.emplace_back(r, c);
                
                int compId = componentIds[r * cols + c];
                
                // Track first cell of each component as its "base" for connectivity
                if (seenComponents.find(compId) == seenComponents.end())
                {
                    seenComponents.insert(compId);
                    componentBaseCells.emplace_back(r, c);
                }
                
                if (v == static_cast<int>(Tool::Engine))
                {
                    engines.emplace_back(r, c);
                }
                else if (v == static_cast<int>(Tool::Cannon))
                {
                    cannons.emplace_back(r, c);
                }
                else if (v == static_cast<int>(Tool::Bumper))
                {
                    bumpers.emplace_back(r, c);
                }
            }
        }
    }

    int componentCount = CountPlacedBlocks();
    if (componentCount < 1)
    {
        vehicleValid = false;
        return;
    }
    if (componentCount > 10)
    {
        vehicleValid = false;
        return;
    }

    if (!componentBaseCells.empty())
    {
        std::set<int> visitedComponents;
        std::vector<int> stack;
        
        int startCompId = componentIds[componentBaseCells[0].first * cols + componentBaseCells[0].second];
        stack.push_back(startCompId);
        visitedComponents.insert(startCompId);
        
        std::map<int, std::pair<int, int>> componentToBase;
        for (auto &bc : componentBaseCells)
        {
            int compId = componentIds[bc.first * cols + bc.second];
            componentToBase[compId] = bc;
        }
        
        while (!stack.empty())
        {
            int currentComp = stack.back();
            stack.pop_back();
            
            auto currentBase = componentToBase[currentComp];
            int r1 = currentBase.first;
            int c1 = currentBase.second;
            
            for (auto &otherEntry : componentToBase)
            {
                int otherComp = otherEntry.first;
                if (otherComp == currentComp || visitedComponents.find(otherComp) != visitedComponents.end())
                {
                    continue;
                }
                
                auto otherBase = otherEntry.second;
                int r2 = otherBase.first;
                int c2 = otherBase.second;
                
                if ((abs(r1 - r2) == 1 && c1 == c2) || (r1 == r2 && abs(c1 - c2) == 1))
                {
                    visitedComponents.insert(otherComp);
                    stack.push_back(otherComp);
                }
            }
        }
        
        size_t totalUniqueComponents = seenComponents.size();
        
        if (visitedComponents.size() != totalUniqueComponents)
        {
            vehicleValid = false;
            return;
        }
    }

    for (auto &engine : engines)
    {
        int engineRow = engine.first;
        int engineCol = engine.second;
        for (int r = 0; r < engineRow; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
                if (gridCells[r * cols + c] > 0)
                {
                    vehicleValid = false;
                    return;
                }
            }
        }
    }

    for (auto &cannon : cannons)
    {
        int cannonRow = cannon.first;
        int cannonCol = cannon.second;
        int cannonCompId = componentIds[cannonRow * cols + cannonCol];
        
        int topmostRow = cannonRow;
        for (int r = cannonRow + 1; r < rows; ++r)
        {
            if (componentIds[r * cols + cannonCol] == cannonCompId)
            {
                topmostRow = r;
            }
            else
            {
                break;
            }
        }
        
        for (int r = topmostRow + 1; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                if (gridCells[r * cols + c] > 0)
                {
                    vehicleValid = false;
                    return;
                }
            }
        }
    }

    std::set<int> processedBumpers;
    for (auto &bumper : bumpers)
    {
        int bumperRow = bumper.first;
        int bumperCol = bumper.second;
        int bumperCompId = componentIds[bumperRow * cols + bumperCol];
        
        if (processedBumpers.count(bumperCompId) > 0) continue;
        processedBumpers.insert(bumperCompId);
        
        int baseRow = -1;
        int baseCol = -1;
        
        for (int r = 0; r < rows - 1; ++r)
        {
            for (int c = 1; c < cols - 1; ++c)
            {
                if (componentIds[r * cols + c] == bumperCompId)
                {
                    bool hasLeft = componentIds[(r+1) * cols + (c-1)] == bumperCompId;
                    bool hasCenter = componentIds[(r+1) * cols + c] == bumperCompId;
                    bool hasRight = componentIds[(r+1) * cols + (c+1)] == bumperCompId;
                    
                    if (hasLeft && hasCenter && hasRight)
                    {
                        baseRow = r;
                        baseCol = c;
                        break;
                    }
                }
            }
            if (baseRow != -1) break;
        }
        
        if (baseRow == -1)
        {
            continue;
        }
        
        bumperRow = baseRow;
        bumperCol = baseCol;
        
        int topmostRow = bumperRow;
        for (int r = bumperRow + 1; r < rows; ++r)
        {
            bool foundBumperPart = false;
            for (int dc = -1; dc <= 1; ++dc)
            {
                int c = bumperCol + dc;
                if (c >= 0 && c < cols && componentIds[r * cols + c] == bumperCompId)
                {
                    topmostRow = r;
                    foundBumperPart = true;
                    break;
                }
            }
            if (!foundBumperPart) break;
        }
        
        for (int r = topmostRow + 1; r < rows; ++r)
        {
            for (int dc = -1; dc <= 1; ++dc)
            {
                int c = bumperCol + dc;
                if (c >= 0 && c < cols)
                {
                    int cellValue = gridCells[r * cols + c];
                    int cellCompId = componentIds[r * cols + c];
                    if (cellValue > 0 && cellCompId != bumperCompId)
                    {
                        vehicleValid = false;
                        return;
                    }
                }
            }
        }
    }

    std::set<int> processedBumpersForCannon;
    for (auto &bumper : bumpers)
    {
        int bumperRow = bumper.first;
        int bumperCol = bumper.second;
        int bumperCompId = componentIds[bumperRow * cols + bumperCol];
        
        if (processedBumpersForCannon.count(bumperCompId) > 0) continue;
        processedBumpersForCannon.insert(bumperCompId);
        
        int baseRow = -1;
        int baseCol = -1;
        
        for (int r = 0; r < rows - 1; ++r)
        {
            for (int c = 1; c < cols - 1; ++c)
            {
                if (componentIds[r * cols + c] == bumperCompId)
                {
                    bool hasLeft = componentIds[(r+1) * cols + (c-1)] == bumperCompId;
                    bool hasCenter = componentIds[(r+1) * cols + c] == bumperCompId;
                    bool hasRight = componentIds[(r+1) * cols + (c+1)] == bumperCompId;
                    
                    if (hasLeft && hasCenter && hasRight)
                    {
                        baseRow = r;
                        baseCol = c;
                        break;
                    }
                }
            }
            if (baseRow != -1) break;
        }
        
        if (baseRow == -1) continue;
        
        if (baseCol - 1 >= 0 && gridCells[baseRow * cols + (baseCol - 1)] == static_cast<int>(Tool::Cannon))
        {
            vehicleValid = false;
            return;
        }
        if (baseCol + 1 < cols && gridCells[baseRow * cols + (baseCol + 1)] == static_cast<int>(Tool::Cannon))
        {
            vehicleValid = false;
            return;
        }
    }

    std::set<int> processedBumpersForAdjacency;
    std::vector<std::pair<int, int>> bumperBases;
    
    for (auto &bumper : bumpers)
    {
        int bumperRow = bumper.first;
        int bumperCol = bumper.second;
        int bumperCompId = componentIds[bumperRow * cols + bumperCol];
        
        if (processedBumpersForAdjacency.count(bumperCompId) > 0) continue;
        processedBumpersForAdjacency.insert(bumperCompId);
        
        int baseRow = -1;
        int baseCol = -1;
        
        for (int r = 0; r < rows - 1; ++r)
        {
            for (int c = 1; c < cols - 1; ++c)
            {
                if (componentIds[r * cols + c] == bumperCompId)
                {
                    bool hasLeft = componentIds[(r+1) * cols + (c-1)] == bumperCompId;
                    bool hasCenter = componentIds[(r+1) * cols + c] == bumperCompId;
                    bool hasRight = componentIds[(r+1) * cols + (c+1)] == bumperCompId;
                    
                    if (hasLeft && hasCenter && hasRight)
                    {
                        baseRow = r;
                        baseCol = c;
                        break;
                    }
                }
            }
            if (baseRow != -1) break;
        }
        
        if (baseRow != -1)
        {
            bumperBases.emplace_back(baseRow, baseCol);
        }
    }
    
    for (size_t i = 0; i < bumperBases.size(); ++i)
    {
        for (size_t j = i + 1; j < bumperBases.size(); ++j)
        {
            int r1 = bumperBases[i].first;
            int c1 = bumperBases[i].second;
            int r2 = bumperBases[j].first;
            int c2 = bumperBases[j].second;
            
            if ((abs(r1 - r2) == 1 && c1 == c2) || (r1 == r2 && abs(c1 - c2) == 1))
            {
                vehicleValid = false;
                return;
            }
        }
    }

    vehicleValid = true;
}
