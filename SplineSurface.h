#ifndef SPLINESURFACE_H
#define SPLINESURFACE_H

#include <cmath>
#include <vector>
#include <utility>
#include <glm/vec3.hpp>
#include "Vertex.h"
#include "Mesh.h"
#include "PointCloud.h"


class SplineSurface : public Mesh
{
    int n_u = 4; // Number of control points for u
    int n_v = 3; // Number of control points for v
    int d_u = 2;
    int d_v = 2;
    float hu = 0.1f;
    float hv = 0.1f;
    std::vector<float> mu; // Knot vector u
    std::vector<float> mv; // Knot vector v
    std::vector<glm::vec3> mc; // Control points, row-wise in the u direction
    glm::vec3 c[4][3]; // Alternative storage in a two-dimensional matrix

    std::pair<glm::vec3, glm::vec3> B2(float tu, float tv, int my_u, int my_v);
    // Hardcoded for degree d_u = d_v = 2
    glm::vec3 evaluateBiquadratic(int my_u, int my_v, glm::vec3 bu, glm::vec3 bv);
    int findKnotInterval(const std::vector<float>& knots,int degree,int controlPointCount,float t);
    void makeBiquadraticSurface();

    std::vector<glm::vec3> sampleTerrainControlPoints(const PointCloud &terrain, int columns, int rows);

    std::vector<float> generateKnotVector(int points);
public:
    SplineSurface();
    SplineSurface(Renderer* renderer);
    SplineSurface(Renderer* renderer,const PointCloud& terrain,int columns,int rows);

};

#endif // SPLINESURFACE_H
