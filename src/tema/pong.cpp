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
    auto camera = GetSceneCamera();
    camera->SetPosition(glm::vec3(0, 0, 50));
    camera->SetRotation(glm::vec3(0, 0, 0));
    camera->Update();
    GetCameraInput()->SetActive(false);

    // Use simple resolution
    glm::ivec2 resolution = window->GetResolution();
    camera->SetOrthographic(0, (float)resolution.x, 0, (float)resolution.y, 0.01f, 400);

    // Game area setup - smaller field in the center
    areaWidth = 800;
    areaHeight = 600;
    areaX = (resolution.x - areaWidth) / 2.0f;
    areaY = (resolution.y - areaHeight) / 2.0f;

    // Paddle setup
    paddleWidth = 15;
    paddleHeight = 120;
    paddleSpeed = 500;
    paddleMargin = 80;  // More distance from edge
    paddle1Y = areaHeight / 2;
    paddle2Y = areaHeight / 2;
    
    // Paddle animation
    paddle1ScaleX = 1.0f;
    paddle1ScaleY = 1.0f;
    paddle2ScaleX = 1.0f;
    paddle2ScaleY = 1.0f;
    paddle1AnimTimer = 0;
    paddle2AnimTimer = 0;
    paddleAnimDuration = 1.0f;

    // Ball setup
    ballRadius = 10;
    ballBaseSpeed = 350;  // Slightly slower to prevent tunneling

    // Bumpers
    showBumpers = false;  // Disabled
    bumperWidth = 20;
    bumperHeight = 150;
    bumper1X = areaWidth * 0.3f;
    bumper1Y = areaHeight / 2;
    bumper2X = areaWidth * 0.7f;
    bumper2Y = areaHeight / 2;
    speedIncreaseOnBumper = 1.2f;

    // Cannons
    useCannons = false;  // Use simple single ball mode
    cannonCount = 3;
    for (int i = 0; i < cannonCount; ++i)
    {
        float t = (i + 1.0f) / (cannonCount + 1.0f);
        cannonPositions.push_back(areaHeight * t);
    }

    // Score
    scoreLeft = 0;
    scoreRight = 0;
    winningScore = 10;
    gameOver = false;

    // Colors
    colorWhite = glm::vec3(1, 1, 1);
    colorRed = glm::vec3(1, 0, 0);
    colorGreen = glm::vec3(0, 1, 0);
    colorBlue = glm::vec3(0, 0.5f, 1);
    colorYellow = glm::vec3(1, 1, 0);

    InitMeshes();
    
    if (useCannons)
    {
        LaunchBallsFromCannons();
    }
    else
    {
        balls.resize(1);
        ResetBall(0, false);
    }
}

void Pong::InitMeshes()
{
    // Rectangle for paddles and bumpers
    Mesh* rect = object2D::CreateSquare("rect", glm::vec3(0, 0, 0), 1.0f, colorWhite, true);
    AddMeshToList(rect);

    // Circle for ball
    Mesh* circle = object2D::CreateCircle("circle", glm::vec3(0, 0, 0), 1.0f, colorWhite, true);
    AddMeshToList(circle);

    // Small square for dotted line and score
    Mesh* dot = object2D::CreateSquare("dot", glm::vec3(0, 0, 0), 1.0f, colorWhite, true);
    AddMeshToList(dot);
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
        
        // Draw winner text (using balls as pixels)
        float centerX = areaWidth / 2;
        float centerY = areaHeight / 2;
        
        glm::mat3 modelMatrix = transform2D::Translate(areaX + centerX, areaY + centerY + 100);
        RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
        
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

    // Update balls
    for (auto &ball : balls)
    {
        if (!ball.active) continue;

        ball.x += ball.vx * deltaTimeSeconds;
        ball.y += ball.vy * deltaTimeSeconds;

        // Collision with all four walls - ball bounces off all edges
        // Left wall
        if (ball.x - ballRadius < 0)
        {
            ball.x = ballRadius;
            ball.vx = -ball.vx;
        }
        
        // Right wall
        if (ball.x + ballRadius > areaWidth)
        {
            ball.x = areaWidth - ballRadius;
            ball.vx = -ball.vx;
        }
        
        // Top wall
        if (ball.y + ballRadius > areaHeight)
        {
            ball.y = areaHeight - ballRadius;
            ball.vy = -ball.vy;
        }
        
        // Bottom wall
        if (ball.y - ballRadius < 0)
        {
            ball.y = ballRadius;
            ball.vy = -ball.vy;
        }
    }

    CheckCollisions(deltaTimeSeconds);

    // Check if all balls are inactive
    bool allInactive = true;
    for (const auto &ball : balls)
    {
        if (ball.active)
        {
            allInactive = false;
            break;
        }
    }

    if (allInactive && useCannons)
    {
        // Launch new round
        LaunchBallsFromCannons();
    }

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

    // Draw bumpers
    if (showBumpers)
    {
        DrawBumper(areaX + bumper1X, areaY + bumper1Y);
        DrawBumper(areaX + bumper2X, areaY + bumper2Y);
    }

    // Draw cannons (if enabled)
    if (useCannons)
    {
        for (float cannonY : cannonPositions)
        {
            // Draw left cannon
            glm::mat3 modelMatrix = transform2D::Translate(areaX + paddleMargin - 20, areaY + cannonY);
            modelMatrix *= transform2D::Scale(10, 10);
            RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
            
            // Draw right cannon
            modelMatrix = transform2D::Translate(areaX + areaWidth - paddleMargin + 20, areaY + cannonY);
            modelMatrix *= transform2D::Scale(10, 10);
            RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
        }
    }

    // Draw balls
    for (const auto &ball : balls)
    {
        if (ball.active)
        {
            DrawBall(areaX + ball.x, areaY + ball.y);
        }
    }
}

void Pong::FrameEnd()
{
}

void Pong::DrawCenterLine()
{
    float borderThickness = 5;
    
    // Draw border frame around the play area
    // Top border
    glm::mat3 modelMatrix = transform2D::Translate(areaX + areaWidth / 2, areaY + areaHeight + borderThickness / 2);
    modelMatrix *= transform2D::Scale(areaWidth + borderThickness * 2, borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Bottom border
    modelMatrix = transform2D::Translate(areaX + areaWidth / 2, areaY - borderThickness / 2);
    modelMatrix *= transform2D::Scale(areaWidth + borderThickness * 2, borderThickness);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Left border
    modelMatrix = transform2D::Translate(areaX - borderThickness / 2, areaY + areaHeight / 2);
    modelMatrix *= transform2D::Scale(borderThickness, areaHeight + borderThickness * 2);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Right border
    modelMatrix = transform2D::Translate(areaX + areaWidth + borderThickness / 2, areaY + areaHeight / 2);
    modelMatrix *= transform2D::Scale(borderThickness, areaHeight + borderThickness * 2);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
    
    // Center dotted line
    float dotSize = 10;
    float dotSpacing = 20;
    float centerX = areaX + areaWidth / 2;

    for (float y = areaY; y < areaY + areaHeight; y += dotSpacing)
    {
        modelMatrix = transform2D::Translate(centerX, y);
        modelMatrix *= transform2D::Scale(dotSize, dotSize);
        RenderMesh2D(meshes["dot"], shaders["VertexColor"], modelMatrix);
    }
}

void Pong::DrawScore()
{
    float ballSize = 12;
    float ballSpacing = 20;
    float topMargin = areaY + areaHeight + 30;
    
    // Left score - horizontal row of balls above left side
    float leftStartX = areaX + areaWidth / 4 - (scoreLeft * ballSpacing / 2);
    for (int i = 0; i < scoreLeft; ++i)
    {
        glm::mat3 modelMatrix = transform2D::Translate(leftStartX + i * ballSpacing, topMargin);
        modelMatrix *= transform2D::Scale(ballSize, ballSize);
        RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
    }

    // Right score - horizontal row of balls above right side
    float rightStartX = areaX + 3 * areaWidth / 4 - (scoreRight * ballSpacing / 2);
    for (int i = 0; i < scoreRight; ++i)
    {
        glm::mat3 modelMatrix = transform2D::Translate(rightStartX + i * ballSpacing, topMargin);
        modelMatrix *= transform2D::Scale(ballSize, ballSize);
        RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
    }
}

void Pong::DrawDigit(int digit, float x, float y, float w, float h, float thickness)
{
    // Unused now - kept for compatibility
    (void)digit;
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)thickness;
}

void Pong::DrawPaddle(float x, float y, float scaleX, float scaleY)
{
    glm::mat3 modelMatrix = transform2D::Translate(x, y);
    modelMatrix *= transform2D::Scale(paddleWidth * scaleX, paddleHeight * scaleY);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
}

void Pong::DrawBall(float x, float y)
{
    glm::mat3 modelMatrix = transform2D::Translate(x, y);
    modelMatrix *= transform2D::Scale(ballRadius, ballRadius);
    RenderMesh2D(meshes["circle"], shaders["VertexColor"], modelMatrix);
}

void Pong::DrawBumper(float x, float y)
{
    glm::mat3 modelMatrix = transform2D::Translate(x, y);
    modelMatrix *= transform2D::Scale(bumperWidth, bumperHeight);
    RenderMesh2D(meshes["rect"], shaders["VertexColor"], modelMatrix);
}

void Pong::ResetBall(int ballIndex, bool towardsLeft)
{
    if (ballIndex < 0 || ballIndex >= (int)balls.size()) return;

    balls[ballIndex].x = areaWidth / 2;
    balls[ballIndex].y = areaHeight / 2;
    balls[ballIndex].speed = ballBaseSpeed;
    
    float angle = (rand() % 60 - 30) * M_PI / 180.0f;
    float direction = towardsLeft ? M_PI : 0;
    
    balls[ballIndex].vx = balls[ballIndex].speed * cos(direction + angle);
    balls[ballIndex].vy = balls[ballIndex].speed * sin(angle);
    balls[ballIndex].active = true;
}

void Pong::ResetAllBalls()
{
    for (size_t i = 0; i < balls.size(); ++i)
    {
        ResetBall(i, i % 2 == 0);
    }
}

void Pong::LaunchBallsFromCannons()
{
    balls.clear();
    
    for (size_t i = 0; i < cannonPositions.size(); ++i)
    {
        // Ball from left cannon
        Ball leftBall;
        leftBall.x = paddleMargin + 30;
        leftBall.y = cannonPositions[i];
        leftBall.speed = ballBaseSpeed;
        leftBall.vx = ballBaseSpeed;
        leftBall.vy = 0;
        leftBall.active = true;
        balls.push_back(leftBall);
        
        // Ball from right cannon
        Ball rightBall;
        rightBall.x = areaWidth - paddleMargin - 30;
        rightBall.y = cannonPositions[i];
        rightBall.speed = ballBaseSpeed;
        rightBall.vx = -ballBaseSpeed;
        rightBall.vy = 0;
        rightBall.active = true;
        balls.push_back(rightBall);
    }
}

void Pong::CheckCollisions(float deltaTime)
{
    float paddle1X = paddleMargin;
    float paddle2X = areaWidth - paddleMargin;

    for (auto &ball : balls)
    {
        if (!ball.active) continue;

        // Check paddle collisions FIRST (before goals)
        float newVx, newVy;
        
        // Check paddle 1 collision
        if (CheckPaddleBallCollision(paddle1X, paddle1Y, paddleWidth, paddleHeight,
                                      ball.x, ball.y, ballRadius,
                                      ball.vx, ball.vy, newVx, newVy))
        {
            ball.vx = newVx;
            ball.vy = newVy;
            // Push ball outside paddle to prevent tunneling
            ball.x = paddle1X + paddleWidth / 2 + ballRadius + 1;
            paddle1AnimTimer = paddleAnimDuration;
        }

        // Check paddle 2 collision
        if (CheckPaddleBallCollision(paddle2X, paddle2Y, paddleWidth, paddleHeight,
                                      ball.x, ball.y, ballRadius,
                                      ball.vx, ball.vy, newVx, newVy))
        {
            ball.vx = newVx;
            ball.vy = newVy;
            // Push ball outside paddle to prevent tunneling
            ball.x = paddle2X - paddleWidth / 2 - ballRadius - 1;
            paddle2AnimTimer = paddleAnimDuration;
        }

        // No goals - ball bounces off all walls now
        // Goals are disabled in this version

        // Check bumper collisions
        if (showBumpers)
        {
            // Bumper 1
            if (ball.x + ballRadius > bumper1X - bumperWidth / 2 &&
                ball.x - ballRadius < bumper1X + bumperWidth / 2 &&
                ball.y + ballRadius > bumper1Y - bumperHeight / 2 &&
                ball.y - ballRadius < bumper1Y + bumperHeight / 2)
            {
                ball.vx = -ball.vx;
                ball.speed *= speedIncreaseOnBumper;
                
                float angle = atan2(ball.vy, ball.vx);
                ball.vx = ball.speed * cos(angle);
                ball.vy = ball.speed * sin(angle);
            }

            // Bumper 2
            if (ball.x + ballRadius > bumper2X - bumperWidth / 2 &&
                ball.x - ballRadius < bumper2X + bumperWidth / 2 &&
                ball.y + ballRadius > bumper2Y - bumperHeight / 2 &&
                ball.y - ballRadius < bumper2Y + bumperHeight / 2)
            {
                ball.vx = -ball.vx;
                ball.speed *= speedIncreaseOnBumper;
                
                float angle = atan2(ball.vy, ball.vx);
                ball.vx = ball.speed * cos(angle);
                ball.vy = ball.speed * sin(angle);
            }
        }
    }
}

bool Pong::CheckPaddleBallCollision(float paddleX, float paddleY, float paddleW, float paddleH,
                                     float ballX, float ballY, float ballR,
                                     float ballVx, float ballVy,
                                     float &newVx, float &newVy)
{
    // AABB collision detection
    if (ballX + ballR > paddleX - paddleW / 2 &&
        ballX - ballR < paddleX + paddleW / 2 &&
        ballY + ballR > paddleY - paddleH / 2 &&
        ballY - ballR < paddleY + paddleH / 2)
    {
        // Only register collision if ball is moving towards the paddle
        bool movingTowardsPaddle = (paddleX < areaWidth / 2 && ballVx < 0) || 
                                    (paddleX >= areaWidth / 2 && ballVx > 0);
        
        if (!movingTowardsPaddle)
        {
            return false;  // Ball is moving away, ignore collision
        }
        
        // Calculate angle based on where ball hits paddle
        float relativeY = (ballY - paddleY) / (paddleH / 2);
        relativeY = glm::clamp(relativeY, -1.0f, 1.0f);  // Clamp to [-1, 1]
        float angle = relativeY * M_PI / 4;  // Max 45 degrees
        
        // Determine direction (left paddle = right, right paddle = left)
        float direction = (paddleX < areaWidth / 2) ? 1 : -1;
        
        // Calculate current ball speed
        float currentSpeed = sqrt(ballVx * ballVx + ballVy * ballVy);
        
        newVx = direction * currentSpeed * cos(angle);
        newVy = currentSpeed * sin(angle);
        
        return true;
    }
    
    return false;
}

void Pong::OnInputUpdate(float deltaTime, int mods)
{
    if (gameOver) return;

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
        if (useCannons)
        {
            LaunchBallsFromCannons();
        }
        else
        {
            ResetBall(0, false);
        }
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

