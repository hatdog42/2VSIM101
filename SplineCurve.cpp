#include "SplineCurve.h"
#include "Physics.h"
#include <glm/vec3.hpp>

class PointCloud;

SplineCurve::SplineCurve(Renderer* renderer) : Mesh(renderer)
{
    mControlPoints = {{200.0f,  50.0f},{400.0f, 200.0f},{600.0f,  50.0f}};
    mKnots = {0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
}

glm::vec2 SplineCurve::evaluate(float t) const
{
    float weightA = (1.0f - t) * (1.0f - t);
    float weightB = 2.0f * t * (1.0f - t);
    float weightC = t * t;

    return weightA * mControlPoints[0] + weightB * mControlPoints[1] + weightC * mControlPoints[2];
}

std::vector<glm::vec3>SplineCurve::mapToSurface(const PointCloud& terrain)
{
    std::vector<glm::vec3> points;
    Physics physics;
    int currentTriangle = 0;

    const auto& vertices = terrain.getVertices();
    const auto& indices = terrain.getTriangleIndices();

    for (int i = 0; i <= 100; ++i) // get "smooth" curv
    {
        float t = static_cast<float>(i) / 100.0f;

        glm::vec2 uv = evaluate(t);
        glm::vec3 position(uv.x, 0.0f, uv.y);

        int triangle = physics.findTriangle(terrain, position, currentTriangle);

        if (triangle == -1) return {};

        currentTriangle = triangle;

        const glm::vec3& A = vertices[indices[3 * triangle]].position;
        const glm::vec3& B = vertices[indices[3 * triangle + 1]].position;
        const glm::vec3& C = vertices[indices[3 * triangle + 2]].position;

        // where in the XZ plane
        glm::vec2 a(A.x, A.z);
        glm::vec2 b(B.x, B.z);
        glm::vec2 c(C.x, C.z);
        glm::vec2 p(position.x, position.z);

        float area = physics.Cross(b - a, c - a);
        if (std::abs(area) < 0.00001f) return {};

        // where on the triangle
        float weightA = physics.Cross(b - p, c - p) / area;
        float weightB = physics.Cross(c - p, a - p) / area;
        float weightC = 1.0f - weightA - weightB;

        position.y = weightA * A.y + weightB * B.y + weightC * C.y;

        points.push_back(position);
    }

    return points;
}

void SplineCurve::buildMesh(const PointCloud& terrain)
{
    buildMesh(mapToSurface(terrain));
}

void SplineCurve::buildMesh(const std::vector<glm::vec3>& points)
{
    mVertices.clear();

    for (const glm::vec3& point : points)
    {
        Vertex vertex{};
        vertex.position = point;
        vertex.position.y += 0.02f;
        vertex.color = glm::vec3(1.0f, 0.15f, 0.05f);
        vertex.textureCoordinate = glm::vec2(0.0f);
        mVertices.push_back(vertex);
    }

    if (!mVertices.empty())
        createBuffers();
}
void SplineCurve::buildTraceMesh(const std::vector<glm::vec3>& controlPoints)
{
    const int count = static_cast<int>(controlPoints.size());
    if (count < 3)
    {
        buildMesh(controlPoints);
        return;
    }

    constexpr int degree = 2;
    constexpr int samplesPerSpan = 8;
    const int spanCount = count - degree;

    // clamped knots repeat the first and last values three times
    std::vector<float> knots(count + degree + 1, 0.0f);
    for (int i = degree + 1; i < count; ++i) knots[i] = static_cast<float>(i - degree);
    for (int i = count; i < static_cast<int>(knots.size()); ++i) knots[i] = static_cast<float>(spanCount);

    std::vector<glm::vec3> points;
    points.reserve(spanCount * samplesPerSpan + 1);

    for (int span = degree; span < count; ++span)
    {
        for (int sample = 0; sample < samplesPerSpan; ++sample)
        {
            const float fraction = static_cast<float>(sample) / samplesPerSpan;
            const float t = knots[span] + fraction * (knots[span + 1] - knots[span]);

            glm::vec3 values[degree + 1];
            for (int j = 0; j <= degree; ++j)values[j] = controlPoints[span - degree + j];

            // de Boor
            for (int round = 1; round <= degree; ++round)
            {
                for (int j = degree; j >= round; --j)
                {
                    const int i = span - degree + j;
                    const float alpha = (t - knots[i]) / (knots[i + degree - round + 1] - knots[i]);

                    values[j] = (1.0f - alpha) * values[j - 1] + alpha * values[j];
                }
            }

            points.push_back(values[degree]);
        }
    }

    points.push_back(controlPoints.back());
    buildMesh(points);
}

