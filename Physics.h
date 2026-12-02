#ifndef PHYSICS_H
#define PHYSICS_H

#include <glm/vec3.hpp>
#include "PointCloud.h"


class Physics
{
    public:
    int findTriangle(const PointCloud& surface, const glm::vec3& position, const int previusTriangle);

    glm::vec3 calculateSlidingAcceleration(const glm::vec3& A,const glm::vec3& B,const glm::vec3& C);

    void ChangeTriangle(glm::vec3& position,glm::vec3& velocity,float radius,const glm::vec3& A,const glm::vec3& B,const glm::vec3& C);

    void Move( glm::vec3& position, glm::vec3& velocity,const glm::vec3& acceleration, float dt);

    void moveWithFriction(glm::vec3& position, glm::vec3& velocity,const glm::vec3& downhillAcceleration, float dt);

    void resolveCollision(glm::vec3& position, glm::vec3& velocity,float radius, const glm::vec3& boxCenter, const glm::vec3& Size);

    void resolveBallCollision(glm::vec3& positionA, glm::vec3& velocityA, float radiusA, glm::vec3& positionB, glm::vec3& velocityB, float radiusB);

    float Cross(glm::vec2 u, glm::vec2 v);
};


#endif //PHYSICS_H
