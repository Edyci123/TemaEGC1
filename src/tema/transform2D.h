#pragma once

#include "utils/glm_utils.h"

namespace transform2D
{
    // Translate matrix
    inline glm::mat3 Translate(float x, float y) {
        return glm::mat3(
            glm::vec3(1, 0, 0),
            glm::vec3(0, 1, 0),
            glm::vec3(x, y, 1)
        );
    }

    inline glm::mat3 Scale(float sx, float sy) {
        return glm::mat3(
            glm::vec3(sx, 0, 0),
            glm::vec3(0, sy, 0),
            glm::vec3(0, 0, 1)
        );
    }

    // Rotate matrix
    inline glm::mat3 Rotate(float radians)
    {
        float c = cos(radians);
        float s = sin(radians);

        return glm::mat3(
            glm::vec3(c, -s, 0.0f),
            glm::vec3(s, c, 0.0f),
            glm::vec3(0.0f, 0.0f, 1.0f)
        );
    }
}   // namespace transform2D
