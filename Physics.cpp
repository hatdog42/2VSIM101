#include "Physics.h"
#include "PointCloud.h"
#include <cmath>
int Physics::findTriangle(const PointCloud& surface, const glm::vec3& position, const int previusTriangle)
{
    int triangle = previusTriangle;

    const auto& vertices = surface.getVertices();
    const auto& indices = surface.getTriangleIndices();
    const auto& neighbours = surface.getNeighbours();

    const glm::vec2 p(position.x, position.z); // y is up
    constexpr float epsilon = 0.00001f;

    int triangleCount = static_cast<int>(indices.size() / 3);

    for (int steps = 0; steps < triangleCount; ++steps)
    {
        if (triangle < 0 || triangle >= triangleCount) return -1; //no neigbour / out of bounds

        int firstIndex = 3 * triangle;

        // get triangle
        const glm::vec3& A = vertices[indices[firstIndex]].position;
        const glm::vec3& B = vertices[indices[firstIndex + 1]].position;
        const glm::vec3& C = vertices[indices[firstIndex + 2]].position;

        // only need x and z to find the triangle
        const glm::vec2 a(A.x, A.z);
        const glm::vec2 b(B.x, B.z);
        const glm::vec2 c(C.x, C.z);

        const float area = Cross(b - a, c - a);

        if (std::abs(area) < epsilon) return -1;

        //barysentrick cordinets
        const float u = Cross(b - p, c - p) / area;
        const float v = Cross(c - p, a - p) / area;
        const float w = 1.0f - u - v;

        if (u >= -epsilon && v >= -epsilon && w >= -epsilon) // is inside the triangle
        {
            return triangle;
        }

        if (u <= v && u <= w)triangle = neighbours[triangle][0];
        else if (v <= w)triangle = neighbours[triangle][1];
        else triangle = neighbours[triangle][2];
    }

    return -1;
}

glm::vec3 Physics::calculateSlidingAcceleration(const glm::vec3& A,const glm::vec3& B,const glm::vec3& C)
{
    glm::vec3 gravity(0.0f, -9.81f, 0.0f);

    glm::vec3 edge1 = B - A; //edges of triangles
    glm::vec3 edge2 = C - A;

    glm::vec3 n = glm::cross(edge1, edge2); //cross product to get normal vector

    float length = glm::length(n); // chek if triangle is good
    if (length < 0.0001) return glm::vec3(0.0f);

    glm::vec3 normal = n / length; //  n / ||n||

    if (normal.y < 0.0f) normal = -normal;

    glm::vec3 acceleration = gravity - glm::dot(gravity, normal) * normal; // get accelaration down slope.  g - force(scalar) * dir of force
    return acceleration;
}

void Physics::ChangeTriangle(glm::vec3& position,glm::vec3& velocity,float radius,const glm::vec3& A,const glm::vec3& B,const glm::vec3& C)
{
    glm::vec3 n = glm::cross(B - A, C - A);
    float length = glm::length(n);

    if (length < 0.0001f) return;

    glm::vec3 normal = n / length;
    if (normal.y < 0.0f) normal = -normal;

    // correct the ball distance above the surface
    float distance = glm::dot(position - A, normal);
    position += (radius - distance) * normal;

    // make velocity parallel to the surface
    velocity -= glm::dot(velocity, normal) * normal;
}

void Physics::Move( glm::vec3& position, glm::vec3& velocity,const glm::vec3& acceleration, float dt)
{
    position += velocity * dt + 0.5f * acceleration * dt * dt;
    velocity += acceleration * dt;
}

void Physics::moveWithFriction(glm::vec3& position, glm::vec3& velocity, const glm::vec3& downhillAcceleration, float dt)
{
    constexpr float g = 9.81f;
    constexpr float staticFriction = 0.7f;
    constexpr float kineticFriction = 0.5f;

    const float downhillSquared = glm::dot(downhillAcceleration, downhillAcceleration);
    const float normalGravity = std::sqrt(std::max(0.0f, g * g - downhillSquared));

    // static friction holds a stopped ball if it is higher than the force puling the ball
    if (glm::length(velocity) < 0.001f && std::sqrt(downhillSquared) <= staticFriction * normalGravity)
    {
        velocity = glm::vec3(0.0f);
        return;
    }

    const glm::vec3 previousVelocity = velocity;
    velocity += downhillAcceleration * dt;

    const float speed = glm::length(velocity);
    const float speedLoss = kineticFriction * normalGravity * dt;

    if (speed <= speedLoss) velocity = glm::vec3(0.0f);
    else velocity *= (speed - speedLoss) / speed;

    position += 0.5f * (previousVelocity + velocity) * dt;
}
void Physics::resolveCollision(glm::vec3& position, glm::vec3& velocity,float radius, const glm::vec3& boxCenter, const glm::vec3& Size)
{
    const glm::vec3 local = position - boxCenter;
    const glm::vec3 closest = glm::clamp(local, -Size, Size);
    const glm::vec3 offset = local - closest;
    const float distanceSquared = glm::dot(offset, offset);

    if (distanceSquared >= radius * radius) return;

    glm::vec3 normal;
    float pushDistance;

    if (distanceSquared > 0.0f)
    {
        const float distance = std::sqrt(distanceSquared);
        normal = offset / distance;
        pushDistance = radius - distance;
    }
    else
    {
        // if the centre is inside the cube push it out through the nearest face
        const glm::vec3 faceDistance = Size - glm::abs(local);
        int axis = 0;
        if (faceDistance.y < faceDistance[axis]) axis = 1;
        if (faceDistance.z < faceDistance[axis]) axis = 2;

        normal = glm::vec3(0.0f);
        normal[axis] = local[axis] < 0.0f ? -1.0f : 1.0f;
        pushDistance = faceDistance[axis] + radius;
    }

    position += pushDistance * normal;

    constexpr float restitution = 0.5f;
    const float speedIntoSurface = glm::dot(velocity, normal);
    if (speedIntoSurface < 0.0f) velocity -= (1.0f + restitution) * speedIntoSurface * normal;
}
void Physics::resolveBallCollision(glm::vec3& positionA, glm::vec3& velocityA,float radiusA, glm::vec3& positionB, glm::vec3& velocityB, float radiusB)
{
    const glm::vec3 offset = positionB - positionA;
    const float radiusSum = radiusA + radiusB;
    const float distanceSquared = glm::dot(offset, offset);
    if (distanceSquared >= radiusSum * radiusSum) return;

    const float distance = std::sqrt(distanceSquared);
    const glm::vec3 normal = distance > 0.0f ? offset / distance : glm::vec3(1.0f, 0.0f, 0.0f);

    // the balls have equal mass, so split the overlap correction evenly
    const glm::vec3 correction = 0.5f * (radiusSum - distance) * normal;
    positionA -= correction;
    positionB += correction;

    const float relativeSpeed = glm::dot(velocityB - velocityA, normal);
    if (relativeSpeed >= 0.0f) return; // already moving apart

    constexpr float restitution = 0.5f;
    const float impulse = -(1.0f + restitution) * relativeSpeed / 2.0f;
    velocityA -= impulse * normal;
    velocityB += impulse * normal;
}
float Physics::Cross(glm::vec2 u, glm::vec2 v)
{
    return u.x * v.y - u.y * v.x;
}