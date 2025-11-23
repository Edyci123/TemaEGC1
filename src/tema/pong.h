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
        void OnWindowResize(int width, int height) override;

        void InitMeshes();
        void DrawCenterLine();
        void DrawScore();
        void DrawPaddle(float x, float y, float scaleX, float scaleY);
        void DrawBall(float x, float y);
        void DrawBumper(float x, float y);
        void DrawDigit(int digit, float x, float y, float w, float h, float thickness);
        void ResetBall(int ballIndex, bool towardsLeft);
        void ResetAllBalls();
        void CheckCollisions(float deltaTime);
        bool CheckPaddleBallCollision(float paddleX, float paddleY, float paddleW, float paddleH,
                                      float ballX, float ballY, float ballRadius,
                                      float ballVx, float ballVy,
                                      float &newVx, float &newVy);
        void LaunchBallsFromCannons();

        struct Ball
        {
            float x, y;
            float vx, vy;
            float speed;
            bool active;
        };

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

        // Balls
        std::vector<Ball> balls;
        float ballRadius;
        float ballBaseSpeed;

        // Bumpers
        bool showBumpers;
        float bumperWidth;
        float bumperHeight;
        float bumper1X, bumper1Y;
        float bumper2X, bumper2Y;
        float speedIncreaseOnBumper;

        // Cannons
        bool useCannons;
        int cannonCount;
        std::vector<float> cannonPositions;  // Y positions

        // Score
        int scoreLeft;
        int scoreRight;
        int winningScore;
        bool gameOver;
        std::string winnerText;

        // Colors
        glm::vec3 colorWhite;
        glm::vec3 colorRed;
        glm::vec3 colorGreen;
        glm::vec3 colorBlue;
        glm::vec3 colorYellow;
    };
}

