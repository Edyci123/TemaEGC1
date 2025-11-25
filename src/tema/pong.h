#pragma once

#include "components/simple_scene.h"
#include <vector>
#include <string>

namespace tema
{
    class Pong : public gfxc::SimpleScene
    {
     public:
        Pong();
        ~Pong();

        void Init() override;
        void SetWindow(WindowObject* window);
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
        void OnWindowResize(int width, int height) override;

     private:

        void InitMeshes();
        void DrawCenterLine();
        void DrawScore();
        void DrawPaddle(float x, float y, float scaleX, float scaleY);
        void DrawBall(float x, float y);
        void ResetBall();
        void CheckCollisions(float deltaTime);
        bool CheckPaddleBallCollision(float deltaTime, float paddleX, float paddleY, float paddleW, float paddleH,
                                      float ballX, float ballY, float ballRadius,
                                      float ballVx, float ballVy,
                                      float &newVx, float &newVy);

        // Game area
        float areaWidth;
        float areaHeight;
        float areaX;
        float areaY;

        // Paddles
        float paddleWidth;
        float paddleHeight;
        float paddleSpeed;
        float paddle1Y;  // Left paddle
        float paddle2Y;  // Right paddle
        float paddleMargin;
        
        // Paddle animation
        float paddle1ScaleX, paddle1ScaleY;
        float paddle2ScaleX, paddle2ScaleY;
        float paddle1AnimTimer;
        float paddle2AnimTimer;
        float paddleAnimDuration;

        // Ball
        float ballX, ballY;
        float ballVx, ballVy;
        float ballSpeed;
        float ballRadius;
        float ballBaseSpeed;

        // Score
        int scoreLeft;
        int scoreRight;
        int winningScore;
        bool gameOver;
        std::string winnerText;

        // Colors
        glm::vec3 colorWhite;
    };
}

