#include "tema/object2D.h"

#include <vector>
#include <cmath>

#include "core/engine.h"
#include "utils/gl_utils.h"


Mesh* object2D::CreateSquare(
    const std::string &name,
    glm::vec3 leftBottomCorner,
    float length,
    glm::vec3 color,
    bool fill)
{
    glm::vec3 corner = leftBottomCorner;

    std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(length, 0, 0), color),
        VertexFormat(corner + glm::vec3(length, length, 0), color),
        VertexFormat(corner + glm::vec3(0, length, 0), color)
    };

    Mesh* square = new Mesh(name);
    std::vector<unsigned int> indices = { 0, 1, 2, 3 };

    if (!fill) {
        square->SetDrawMode(GL_LINE_LOOP);
    } else {
        // Draw 2 triangles. Add the remaining 2 indices
        indices.push_back(0);
        indices.push_back(2);
    }

    square->InitFromData(vertices, indices);
    return square;
}

Mesh* object2D::CreateCircle(
    const std::string &name,
    glm::vec3 center,
    float radius,
    glm::vec3 color,
    bool fill)
{
    const int segments = 36;
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    if (fill)
    {
        // Center vertex
        vertices.push_back(VertexFormat(center, color));

        // Circle vertices
        for (int i = 0; i <= segments; ++i)
        {
            float angle = 2.0f * M_PI * i / segments;
            float x = center.x + radius * cos(angle);
            float y = center.y + radius * sin(angle);
            vertices.push_back(VertexFormat(glm::vec3(x, y, center.z), color));
        }

        // Triangle fan indices
        for (int i = 1; i <= segments; ++i)
        {
            indices.push_back(0);
            indices.push_back(i);
            indices.push_back(i + 1);
        }
    }
    else
    {
        // Circle vertices for outline
        for (int i = 0; i < segments; ++i)
        {
            float angle = 2.0f * M_PI * i / segments;
            float x = center.x + radius * cos(angle);
            float y = center.y + radius * sin(angle);
            vertices.push_back(VertexFormat(glm::vec3(x, y, center.z), color));
        }

        // Line loop indices
        for (int i = 0; i < segments; ++i)
        {
            indices.push_back(i);
        }
    }

    Mesh* circle = new Mesh(name);
    if (!fill)
    {
        circle->SetDrawMode(GL_LINE_LOOP);
    }
    else
    {
        circle->SetDrawMode(GL_TRIANGLES);
    }

    circle->InitFromData(vertices, indices);
    return circle;
}
