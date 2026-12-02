#ifndef SPLINECURVE_H
#define SPLINECURVE_H

#include <vector>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include "Mesh.h"
#include "PointCloud.h"

class SplineCurve : public Mesh
{
public:
    SplineCurve(Renderer* renderer);
    glm::vec2 evaluate(float t) const;
    std::vector<glm::vec3>mapToSurface(const PointCloud& terrain);
    void buildMesh(const PointCloud& terrain);
    void buildMesh(const std::vector<glm::vec3>& points);
    void buildTraceMesh(const std::vector<glm::vec3>& controlPoints);

private:
    std::vector<glm::vec2> mControlPoints; // points in uv plane
    std::vector<float> mKnots; // knot vector
    int mDegree = 2;
};

#endif // SPLINECURVE_H
