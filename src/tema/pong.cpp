#include "tema/pong.h"

#include <iostream>
#include <cmath>

#include "tema/transform2D.h"
#include "tema/object2D.h"

using namespace std;
using namespace tema;

Pong::Pong()
{
}

Pong::~Pong()
{
}

void Pong::Init()
{
    // Initialize game variables
    areaWidth = 1200;
    areaHeight = 650;
    
    // Get resolution and set up camera
    glm::ivec2 resolution = window->GetResolution();
    areaX = (resolution.x - areaWidth) / 2;
    areaY = (resolution.y - areaHeight) / 2;

    auto camera = GetSceneCamera();
    camera->SetOrthographic(0, (float)resolution.x, 0, (float)resolution.y, 0.01f, 400);
    camera->SetPosition(glm::vec3(0, 0, 50));
    camera->SetRotation(glm::vec3(0, 0, 0));
    camera->Update();
    GetCameraInput()->SetActive(false);

    paddleWidth = 20;
    paddleHeight = 100;
    paddleSpeed = 400;
    paddleMargin = 50;

    paddle1Y = areaHeight / 2;
    paddle2Y = areaHeight / 2;
    
    paddle1ScaleX = 1; paddle1ScaleY = 1;
    paddle2ScaleX = 1; paddle2ScaleY = 1;
    paddle1AnimTimer = 0;
    paddle2AnimTimer = 0;
    paddleAnimDuration = 0.2f;

    ballRadius = 10;
    ballBaseSpeed = 400;
    ResetBall();

    scoreLeft = 0;
    scoreRight = 0;
    winningScore = 10;
    gameOver = false;
    winnerText = "";

    colorWhite = glm::vec3(1, 1, 1);

    InitMeshes();
}

void Pong::SetWindow(WindowObject* window)
{
    this->window = window;
}

void Pong::InitMeshes()
{
    // Rectangle for paddles and borders
    Mesh* rect = object2D::CreateSquare("rect", glm::vec3(0, 0, 0), 1.0f, colorWhite, true);
    AddMeshToList(rect);

    // Circle for ball and score
    Mesh* circle = object2D::CreateCircle("circle", glm::vec3(0, 0, 0), 1.0f, colorWhite, true);
    AddMeshToList(circle);
}

void Pong::FrameStart()
{
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Pong::Update(float deltaTimeSeconds)
{
    if (gameOver)
    {
        // Display winner
        DrawCenterLine();
        DrawScore();
        
        // Draw winner text (using ball as pixel for simplicity or just freeze state)
        // For now, just freeze the game state visually but keep drawing
        return;
    }

    // Update paddle animations
    if (paddle1AnimTimer > 0)
    {
        paddle1AnimTimer -= deltaTimeSeconds;
        float t = paddle1AnimTimer / paddleAnimDuration;
        float pulse = 1.0f + 0.2f * sin(t * M_PI * 6);
        paddle1ScaleX = pulse;
        paddle1ScaleY = pulse;
    }
    else
    {
        paddle1ScaleX = 1.0f;
        paddle1ScaleY = 1.0f;
    }

    if (paddle2AnimTimer > 0)
    {
        paddle2AnimTimer -= deltaTimeSeconds;
        float t = paddle2AnimTimer / paddleAnimDuration;
        float pulse = 1.0f + 0.2f * sin(t * M_PI * 6);
        paddle2ScaleX = pulse;
        paddle2ScaleY = pulse;
    }
    else
    {
        paddle2ScaleX = 1.0f;
        paddle2ScaleY = 1.0f;
    }

    // Update ball
    ballX += ballVx * deltaTimeSeconds;
    ballY += ballVy * deltaTimeSeconds;

    // Collision with walls
    // Left wall - GOAL for Right Player
    if (ballX - ballRadius < 0)
    {
        scoreRight++;
        ResetBall();
    }
    
    // Right wall - GOAL for Left Player
    if (ballX + ballRadius > areaWidth)
    {
        scoreLeft++;
        ResetBall();
    }
    
    // Top wall
    if (ballY + ballRadius > areaHeight)
    {
        ballY = areaHeight - ballRadius;
        ballVy = -ballVy;
    }
    
    // Bottom wall
    if (ballY - ballRadius < 0)
    {
        ballY = ballRadius;
        ballVy = -ballVy;
    }

    CheckCollisions(deltaTimeSeconds);

    // Check win condition
    if (scoreLeft >= winningScore)
    {
        gameOver = true;
        winnerText = "LEFT WINS!";
    }
    else if (scoreRight >= winningScore)
    {
        gameOver = true;
        winnerText = "RIGHT WINS!";
    }

    // Draw everything
    DrawCenterLine();
    DrawScore();

    // Draw paddles
    float paddle1X = areaX + paddleMargin;
    float paddle2X = areaX + areaWidth - paddleMargin;
    DrawPaddle(paddle1X, areaY + paddle1Y, paddle1ScaleX, paddle1ScaleY);
    DrawPaddle(paddle2X, areaY + paddle2Y, paddle2ScaleX, paddle2ScaleY);

    // Draw ball
    DrawBall(areaX + ballX, areaY + ballY);
}

void Pong::FrameEnd()
{
}

void Pong::DrawCenterLine()
{
    float borderThickness = 10; 
    
    // Draw border frame around the play area
    // Top border
    glm::mat3 modelMatrix = transform2D::Translate(areaX - borderThickness, areaY + areaHeight);
    modelMatrix *= transform2D::Scale(areaWidth + 2 * borderThickness, borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Bottom border
    modelMatrix = transform2D::Translate(areaX - borderThickness, areaY - borderThickness);
    modelMatrix *= transform2D::Scale(areaWidth + 2 * borderThickness, borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Left border
    modelMatrix = transform2D::Translate(areaX - borderThickness, areaY - borderThickness);
    modelMatrix *= transform2D::Scale(borderThickness, areaHeight + 2 * borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Right border
    modelMatrix = transform2D::Translate(areaX + areaWidth, areaY - borderThickness);
    modelMatrix *= transform2D::Scale(borderThickness, areaHeight + 2 * borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Center dotted line
    float dotSize = 5;
    float dotSpacing = 15;
    float centerX = areaX + areaWidth / 2;

    for (float y = areaY; y < areaY + areaHeight; y += dotSpacing * 2)
    {
        modelMatrix = transform2D::Translate(centerX - dotSize / 2, y);
        modelMatrix *= transform2D::Scale(dotSize, dotSpacing);
        RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    }
}

void Pong::DrawScore()
{
    float ballSize = 15;
    float spacing = 20;
    float topMargin = areaY + areaHeight - 40;
    
    // Left score (balls)
    for (int i = 0; i < scoreLeft; ++i)
    {
        float x = areaX + areaWidth / 2 - 50 - (i * spacing);
        glm::mat3 modelMatrix = transform2D::Translate(x, topMargin);
        modelMatrix *= transform2D::Scale(ballSize, ballSize);
        RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
    }

    // Right score (balls)
    for (int i = 0; i < scoreRight; ++i)
    {
        float x = areaX + areaWidth / 2 + 50 + (i * spacing);
        glm::mat3 modelMatrix = transform2D::Translate(x, topMargin);
        modelMatrix *= transform2D::Scale(ballSize, ballSize);
        RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
    }
}

void Pong::DrawPaddle(float x, float y, float scaleX, float scaleY)
{
    glm::mat3 modelMatrix = transform2D::Translate(x - (paddleWidth * scaleX) / 2, y - (paddleHeight * scaleY) / 2);
    modelMatrix *= transform2D::Scale(paddleWidth * scaleX, paddleHeight * scaleY);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
}

void Pong::DrawBall(float x, float y)
{
    glm::mat3 modelMatrix = transform2D::Translate(x, y);
    modelMatrix *= transform2D::Scale(ballRadius, ballRadius);
    RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
}

void Pong::ResetBall()
{
    ballX = areaWidth / 2;
    ballY = areaHeight / 2;
    ballSpeed = ballBaseSpeed;
    
    float angle = (rand() % 60 - 30) * M_PI / 180.0f;
    // Random direction left or right
    bool towardsLeft = rand() % 2 == 0;
    float direction = towardsLeft ? M_PI : 0;
    
    ballVx = ballSpeed * cos(direction + angle);
    ballVy = ballSpeed * sin(angle);
}

void Pong::CheckCollisions(float deltaTime)
{
    float paddle1X = paddleMargin;
    float paddle2X = areaWidth - paddleMargin;

    float newVx, newVy;
    
    // Check paddle 1 collision
    if (CheckPaddleBallCollision(deltaTime, paddle1X, paddle1Y, paddleWidth, paddleHeight,
                                  ballX, ballY, ballRadius,
                                  ballVx, ballVy, newVx, newVy))
    {
        ballVx = newVx;
        ballVy = newVy;
        // Push ball outside paddle to prevent tunneling
        ballX = paddle1X + paddleWidth / 2 + ballRadius + 1;
        paddle1AnimTimer = paddleAnimDuration;
    }

    // Check paddle 2 collision
    if (CheckPaddleBallCollision(deltaTime, paddle2X, paddle2Y, paddleWidth, paddleHeight,
                                  ballX, ballY, ballRadius,
                                  ballVx, ballVy, newVx, newVy))
    {
        ballVx = newVx;
        ballVy = newVy;
        // Push ball outside paddle to prevent tunneling
        ballX = paddle2X - paddleWidth / 2 - ballRadius - 1;
        paddle2AnimTimer = paddleAnimDuration;
    }
}

bool Pong::CheckPaddleBallCollision(float deltaTime, float paddleX, float paddleY, float paddleW, float paddleH,
                                     float ballX, float ballY, float ballR,
                                     float ballVx, float ballVy,
                                     float &newVx, float &newVy)
{
    // Calculate previous position
    float prevBallX = ballX - ballVx * deltaTime;
    float prevBallY = ballY - ballVy * deltaTime;
    
    // AABB collision detection (Standard check)
    bool collision = (ballX + ballR > paddleX - paddleW / 2 &&
                      ballX - ballR < paddleX + paddleW / 2 &&
                      ballY + ballR > paddleY - paddleH / 2 &&
                      ballY - ballR < paddleY + paddleH / 2);
                      
    // Tunneling check (Swept AABB approximation)
    // Check if we crossed the paddle boundary
    bool crossed = false;
    
    if (paddleX < areaWidth / 2) // Left paddle
    {
        // Moving left towards paddle?
        if (ballVx < 0)
        {
            float paddleRight = paddleX + paddleW / 2;
            // Check if we crossed the right edge of the paddle
            if (prevBallX - ballR >= paddleRight && ballX - ballR <= paddleRight)
            {
                // Check if Y was within range at the point of crossing
                // Simple approximation: check if current Y is within range (or extended range)
                // Better: interpolate Y at the X crossing point
                float t = (paddleRight - (prevBallX - ballR)) / ((ballX - ballR) - (prevBallX - ballR));
                float intersectY = prevBallY + t * (ballY - prevBallY);
                
                if (intersectY + ballR >= paddleY - paddleH / 2 && 
                    intersectY - ballR <= paddleY + paddleH / 2)
                {
                    crossed = true;
                }
            }
        }
    }
    else // Right paddle
    {
        // Moving right towards paddle?
        if (ballVx > 0)
        {
            float paddleLeft = paddleX - paddleW / 2;
            // Check if we crossed the left edge of the paddle
            if (prevBallX + ballR <= paddleLeft && ballX + ballR >= paddleLeft)
            {
                float t = (paddleLeft - (prevBallX + ballR)) / ((ballX + ballR) - (prevBallX + ballR));
                float intersectY = prevBallY + t * (ballY - prevBallY);
                
                if (intersectY + ballR >= paddleY - paddleH / 2 && 
                    intersectY - ballR <= paddleY + paddleH / 2)
                {
                    crossed = true;
                }
            }
        }
    }

    if (collision || crossed)
    {
        // Only register collision if ball is moving towards the paddle
        bool movingTowardsPaddle = (paddleX < areaWidth / 2 && ballVx < 0) || 
                                    (paddleX >= areaWidth / 2 && ballVx > 0);
        
        if (!movingTowardsPaddle)
        {
            return false;  // Ball is moving away, ignore collision
        }
        
        // REFLECTION LOGIC
        // Use the Y position at impact if crossed, otherwise current Y
        float impactY = ballY;
        // If crossed, we could use the intersection Y, but using current Y is usually fine for the angle calculation
        // unless the speed is extremely high. Let's stick to current Y for simplicity of angle calc.
        
        float angle = (impactY - paddleY) / (paddleH / 2.0f);
        
        // Clamp
        if (angle > 1.0f) angle = 1.0f;
        if (angle < -1.0f) angle = -1.0f;
        
        // Convert to radians (using max angle)
        float maxBounceAngle = M_PI / 3.0f;
        angle = angle * maxBounceAngle;
        
        if (paddleX < areaWidth / 2) // Left paddle
        {
            float currentSpeed = sqrt(ballVx*ballVx + ballVy*ballVy);
            // Increase speed slightly on hit
            currentSpeed *= 1.1f;
            newVx = currentSpeed * cos(angle);
            newVy = currentSpeed * sin(angle);
        }
        else // Right paddle
        {
            float currentSpeed = sqrt(ballVx*ballVx + ballVy*ballVy);
            // Increase speed slightly on hit
            currentSpeed *= 1.1f;
            newVx = -currentSpeed * cos(angle);
            newVy = currentSpeed * sin(angle);
        }
        
        return true;
    }
    
    return false;
}

void Pong::OnInputUpdate(float deltaTime, int mods)
{
    if (gameOver) 
    {
        if (window->KeyHold(GLFW_KEY_R))
        {
            scoreLeft = 0;
            scoreRight = 0;
            gameOver = false;
            ResetBall();
        }
        return;
    }

    // Player 1 (W/S)
    if (window->KeyHold(GLFW_KEY_W))
    {
        paddle1Y += paddleSpeed * deltaTime;
        if (paddle1Y + paddleHeight / 2 > areaHeight)
            paddle1Y = areaHeight - paddleHeight / 2;
    }
    if (window->KeyHold(GLFW_KEY_S))
    {
        paddle1Y -= paddleSpeed * deltaTime;
        if (paddle1Y - paddleHeight / 2 < 0)
            paddle1Y = paddleHeight / 2;
    }

    // Player 2 (Arrow keys)
    if (window->KeyHold(GLFW_KEY_UP))
    {
        paddle2Y += paddleSpeed * deltaTime;
        if (paddle2Y + paddleHeight / 2 > areaHeight)
            paddle2Y = areaHeight - paddleHeight / 2;
    }
    if (window->KeyHold(GLFW_KEY_DOWN))
    {
        paddle2Y -= paddleSpeed * deltaTime;
        if (paddle2Y - paddleHeight / 2 < 0)
            paddle2Y = paddleHeight / 2;
    }

    // Reset game with R
    if (window->KeyHold(GLFW_KEY_R))
    {
        scoreLeft = 0;
        scoreRight = 0;
        gameOver = false;
        ResetBall();
    }
}

void Pong::OnKeyPress(int key, int mods)
{
}

void Pong::OnKeyRelease(int key, int mods)
{
}

void Pong::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
}

void Pong::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
}

void Pong::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}

void Pong::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}

void Pong::OnWindowResize(int width, int height)
{
}