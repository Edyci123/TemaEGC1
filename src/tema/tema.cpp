#include "tema/tema.h"

#include <iostream>
#include <string>
#include <vector>

using namespace std;
using namespace tema;

/*
 *  To find out more about `FrameStart`, `Update`, `FrameEnd`
 *  and the order in which they are called, see `world.cpp`.
 */

Tema::Tema() {}

Tema::~Tema() {}

void Tema::Init() {
  renderCameraTarget = false;

  camera = new implemented::Camera();
  camera->Set(glm::vec3(0, 2, 3.5f), glm::vec3(0, 1, 0), glm::vec3(0, 1, 0));

  {
    Mesh *mesh = new Mesh("box");
    mesh->LoadMesh(
        PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"),
        "box.obj");
    meshes[mesh->GetMeshID()] = mesh;
  }

  {
    Mesh *mesh = new Mesh("sphere");
    mesh->LoadMesh(
        PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"),
        "sphere.obj");
    meshes[mesh->GetMeshID()] = mesh;
  }

  isPerspective = true;
  fov = 60.0f;

  float aspectRatio = window->props.aspectRatio;
  orthoLeft = -5.0f;
  orthoRight = 5.0f;
  orthoBottom = -5.0f / aspectRatio;
  orthoTop = 5.0f / aspectRatio;

  projectionMatrix = glm::perspective(RADIANS(60), aspectRatio, 0.01f, 200.0f);
}

void Tema::FrameStart() {
  // Clears the color buffer (using the previously set color) and depth buffer
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glm::ivec2 resolution = window->GetResolution();
  // Sets the screen area where to draw
  glViewport(0, 0, resolution.x, resolution.y);
}

void Tema::Update(float deltaTimeSeconds) {
  {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, RADIANS(45.0f), glm::vec3(0, 1, 0));

    RenderMesh(meshes["box"], shaders["VertexNormal"], modelMatrix);
  }

  {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(2, 0.5f, 0));
    modelMatrix = glm::rotate(modelMatrix, RADIANS(60.0f), glm::vec3(1, 0, 0));
    RenderMesh(meshes["box"], shaders["VertexNormal"], modelMatrix);
  }

  {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(-2, 0.5f, 0));
    RenderMesh(meshes["box"], shaders["Simple"], modelMatrix);
  }

  {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(1.8f, 0.9f, 2.6f));
    modelMatrix = glm::rotate(modelMatrix, RADIANS(75.0f), glm::vec3(0, 0, 1));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(0.8f, 1.0f, 0.8f));
    RenderMesh(meshes["sphere"], shaders["Simple"], modelMatrix);
  }

  {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, glm::vec3(-2.2f, 0.6f, 2.0f));
    modelMatrix = glm::rotate(modelMatrix, RADIANS(120.0f), glm::vec3(0, 1, 0));
    modelMatrix = glm::rotate(modelMatrix, RADIANS(20.0f), glm::vec3(1, 0, 0));
    modelMatrix = glm::scale(modelMatrix, glm::vec3(1.1f, 0.5f, 1.1f));
    RenderMesh(meshes["box"], shaders["VertexNormal"], modelMatrix);
  }

  // Render the camera target. This is useful for understanding where
  // the rotation point is, when moving in third-person camera mode.
  if (renderCameraTarget) {
    glm::mat4 modelMatrix = glm::mat4(1);
    modelMatrix = glm::translate(modelMatrix, camera->GetTargetPosition());
    modelMatrix = glm::scale(modelMatrix, glm::vec3(0.1f));
    RenderMesh(meshes["sphere"], shaders["VertexNormal"], modelMatrix);
  }
}

void Tema::FrameEnd() {
  DrawCoordinateSystem(camera->GetViewMatrix(), projectionMatrix);
}

void Tema::RenderMesh(Mesh *mesh, Shader *shader,
                      const glm::mat4 &modelMatrix) {
  if (!mesh || !shader || !shader->program)
    return;

  // Render an object using the specified shader and the specified position
  shader->Use();
  glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE,
                     glm::value_ptr(camera->GetViewMatrix()));
  glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE,
                     glm::value_ptr(projectionMatrix));
  glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE,
                     glm::value_ptr(modelMatrix));

  mesh->Render();
}

/*
 *  These are callback functions. To find more about callbacks and
 *  how they behave, see `input_controller.h`.
 */

void Tema::OnInputUpdate(float deltaTime, int mods) {
  // move the camera only if MOUSE_RIGHT button is pressed
  if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
    float cameraSpeed = 2.0f;

    if (window->KeyHold(GLFW_KEY_W)) {
      camera->MoveForward(cameraSpeed * deltaTime);
    }

    if (window->KeyHold(GLFW_KEY_A)) {
      camera->TranslateRight(-cameraSpeed * deltaTime);
    }

    if (window->KeyHold(GLFW_KEY_S)) {
      camera->MoveForward(-cameraSpeed * deltaTime);
    }

    if (window->KeyHold(GLFW_KEY_D)) {
      camera->TranslateRight(cameraSpeed * deltaTime);
    }

    if (window->KeyHold(GLFW_KEY_Q)) {
      camera->TranslateUpward(-cameraSpeed * deltaTime);
    }

    if (window->KeyHold(GLFW_KEY_E)) {
      camera->TranslateUpward(cameraSpeed * deltaTime);
    }
  }

  if (isPerspective) {
    float fovSpeed = 30.0f * deltaTime;

    if (window->KeyHold(GLFW_KEY_I)) {
      fov += fovSpeed;
      if (fov > 120.0f)
        fov = 120.0f;
      projectionMatrix = glm::perspective(
          RADIANS(fov), window->props.aspectRatio, 0.01f, 200.0f);
    }

    if (window->KeyHold(GLFW_KEY_K)) {
      fov -= fovSpeed;
      if (fov < 5.0f)
        fov = 5.0f;
      projectionMatrix = glm::perspective(
          RADIANS(fov), window->props.aspectRatio, 0.01f, 200.0f);
    }
  }

  if (!isPerspective) {
    float orthoSpeed = 2.0f * deltaTime;

    if (window->KeyHold(GLFW_KEY_I)) {
      orthoRight += orthoSpeed;
      orthoLeft -= orthoSpeed;
      projectionMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom,
                                    orthoTop, 0.01f, 200.0f);
    }

    if (window->KeyHold(GLFW_KEY_K)) {
      orthoRight -= orthoSpeed;
      orthoLeft += orthoSpeed;
      if (orthoRight - orthoLeft < 1.0f) {
        orthoRight = orthoLeft + 1.0f;
      }
      projectionMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom,
                                    orthoTop, 0.01f, 200.0f);
    }

    if (window->KeyHold(GLFW_KEY_U)) {
      orthoTop += orthoSpeed;
      orthoBottom -= orthoSpeed;
      projectionMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom,
                                    orthoTop, 0.01f, 200.0f);
    }

    if (window->KeyHold(GLFW_KEY_J)) {
      orthoTop -= orthoSpeed;
      orthoBottom += orthoSpeed;
      if (orthoTop - orthoBottom < 1.0f) {
        orthoTop = orthoBottom + 1.0f;
      }
      projectionMatrix = glm::ortho(orthoLeft, orthoRight, orthoBottom,
                                    orthoTop, 0.01f, 200.0f);
    }
  }
}

void Tema::OnKeyPress(int key, int mods) {
  // Add key press event
  if (key == GLFW_KEY_T) {
    renderCameraTarget = !renderCameraTarget;
  }

  if (key == GLFW_KEY_O) {
    isPerspective = false;
    projectionMatrix =
        glm::ortho(orthoLeft, orthoRight, orthoBottom, orthoTop, 0.01f, 200.0f);
  }

  if (key == GLFW_KEY_P) {
    isPerspective = true;
    projectionMatrix = glm::perspective(RADIANS(fov), window->props.aspectRatio,
                                        0.01f, 200.0f);
  }
}

void Tema::OnKeyRelease(int key, int mods) {
  // Add key release event
}

void Tema::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {
  // Add mouse move event

  if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
    float sensivityOX = 0.001f;
    float sensivityOY = 0.001f;

    if (window->GetSpecialKeyState() == 0) {
      renderCameraTarget = false;
      camera->RotateFirstPerson_OY(-deltaX * sensivityOY);
      camera->RotateFirstPerson_OX(-deltaY * sensivityOX);
    }

    if (window->GetSpecialKeyState() & GLFW_MOD_CONTROL) {
      renderCameraTarget = true;
      camera->RotateThirdPerson_OY(-deltaX * sensivityOY);
      camera->RotateThirdPerson_OX(-deltaY * sensivityOX);
    }
  }
}

void Tema::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {
  // Add mouse button press event
}

void Tema::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {
  // Add mouse button release event
}

void Tema::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}

void Tema::OnWindowResize(int width, int height) {}
