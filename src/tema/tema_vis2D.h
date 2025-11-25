#include "tema/pong.h"

namespace tema
{
    class TemaVis2D : public gfxc::SimpleScene
    {
     public:
        struct ViewportSpace
        {
            ViewportSpace() : x(0), y(0), width(1), height(1) {}
            ViewportSpace(int x, int y, int width, int height)
                : x(x), y(y), width(width), height(height) {}
            int x;
            int y;
            int width;
            int height;
        };

     public:
        TemaVis2D();
        ~TemaVis2D();

        void Init() override;

     private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;

        void InitMeshes();
        void DrawEditor();
        void DrawPalette();
        void DrawGrid();
        void DrawTopBar();
        void DrawRect(const std::string &meshName, const glm::vec2 &pos, const glm::vec2 &size);
        bool IsInside(const glm::vec2 &pos, const glm::vec2 &size, const glm::vec2 &p) const;
        glm::vec2 ScreenToLogical(int mouseX, int mouseY) const;
        void DrawGhost();
        std::string MeshForTool(int val) const;
        void MarkDirty();
        void RecomputeValidity();
        int CountPlacedBlocks() const;

     protected:
        enum class Tool
        {
            None = 0,
            Bumper = 1,
            Cannon = 2,
            Engine = 3,
            Block = 4
        };

        void DrawBlock(Tool tool, const glm::vec2 &pos, float size);
        std::vector<std::pair<int, int>> GetBlockCells(Tool tool, int row, int col) const;
        bool CanPlaceBlock(Tool tool, int row, int col) const;
        void PlaceBlock(Tool tool, int row, int col);
        void RemoveBlockAt(int row, int col);

        struct EditorLayout
        {
            int rows = 9;
            int cols = 17;
            float cellSize = 24.0f;
            float margin = 10.0f;
            float paletteWidth = 180.0f;
            float topBarHeight = 90.0f;
            float gridWidth = 0.0f;
            float gridHeight = 0.0f;
            float slotHeight = 0.0f;
            float paletteHeight = 0.0f;
            glm::vec2 gridOrigin = glm::vec2(0);
            glm::vec2 topBarOrigin = glm::vec2(0);
            glm::vec2 paletteOrigin = glm::vec2(0);
            glm::vec2 origin = glm::vec2(0);
            float totalWidth = 0.0f;
            float totalHeight = 0.0f;
        } layout;

        glm::mat3 modelMatrix;

        struct UIRegions
        {
            glm::vec2 slotPos[4];
            glm::vec2 slotSize;
            glm::vec2 startButtonPos;
            glm::vec2 startButtonSize;
        } ui;

        Tool selectedTool = Tool::Block;
        std::vector<int> gridCells;
        int nextComponentId = 1;  // Unique ID for each component placed
        std::vector<int> componentIds;  // Same size as gridCells, stores component ID

        // Drag state
        bool isDragging = false;
        bool leftHeld = false;
        Tool dragTool = Tool::None;
        glm::vec2 cursorLogical = glm::vec2(0.0f);

        // Validation state
        bool vehicleValid = false;
        bool dirtyValidity = true;

        // Pong Game
        Pong* pongGame;
        bool isPlaying;
    };
}   // namespace tema
