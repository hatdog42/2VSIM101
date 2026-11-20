#include "TerrainBallPlacment.h"

#include <cmath>
#include <limits>

#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>

std::optional<TerrainBallPlacment::Hit> TerrainBallPlacment::PlaceBall(float x, float y,float width, float height, const glm::mat4& inverseViewProjection,const PointCloud& terrain)
{
    const float ndcX = 2.0f * x / width - 1.0f;
    const float ndcY = 2.0f * y / height - 1.0f;

    const glm::vec4 nearPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);
    const glm::vec4 farPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);

    const glm::vec3 rayOrigin = glm::vec3(nearPoint) / nearPoint.w;
    const glm::vec3 rayEnd = glm::vec3(farPoint) / farPoint.w;
    const glm::vec3 rayDirection = rayEnd - rayOrigin;

    const auto& vertices = terrain.getVertices();
    const auto& indices = terrain.getTriangleIndices();

    float closestT = std::numeric_limits<float>::infinity();
    std::optional<Hit> hit;
    for (std::size_t i = 0; i + 2 < indices.size(); i += 3)
    {
        const glm::vec3& a = vertices[indices[i]].position;
        const glm::vec3& b = vertices[indices[i + 1]].position;
        const glm::vec3& c = vertices[indices[i + 2]].position;

        const glm::vec3 edgeAB = b - a;
        const glm::vec3 edgeAC = c - a;
        const glm::vec3 p = glm::cross(rayDirection, edgeAC);
        const float determinant = glm::dot(edgeAB, p);
        if (std::abs(determinant) < 0.000001f) continue;

        const glm::vec3 offset = rayOrigin - a;
        const float u = glm::dot(offset, p) / determinant;
        const glm::vec3 q = glm::cross(offset, edgeAB);
        const float v = glm::dot(rayDirection, q) / determinant;
        if (u < 0.0f || v < 0.0f || u + v > 1.0f) continue;

        const float t = glm::dot(edgeAC, q) / determinant;
        if (t > 0.0f && t < closestT)
        {
            closestT = t;
            hit = Hit{rayOrigin + t * rayDirection, i / 3};
        }
    }

    return hit;
}
