#ifndef TERRAIN_BALL_PLACMENT_H
#define TERRAIN_BALL_PLACMENT_H
#include <optional>
#include <glm/fwd.hpp>
#include <glm/vec3.hpp>

#include "PointCloud.h"

class TerrainBallPlacment
{
    public:
    struct Hit
    {
        glm::vec3 position;
        std::size_t triangleIndex;
    };

    std::optional<TerrainBallPlacment::Hit> PlaceBall(float x, float y,float width ,float height, const glm::mat4& inverseViewProjection, const PointCloud& terrain);
};

#endif // TERRAIN_BALL_PLACMENT_H
