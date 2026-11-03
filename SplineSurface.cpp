#include "SplineSurface.h"

#include "Vertex.h"
#include "Physics.h"


SplineSurface::SplineSurface(Renderer* renderer) : Mesh(renderer) // test version
{
    n_u = 4;
    n_v = 3;
    d_u = 2;
    d_v = 2;

    // Initialize knot vectors.
    mu.push_back(0);
    mu.push_back(0);
    mu.push_back(0);
    mu.push_back(1);
    mu.push_back(2);
    mu.push_back(2);
    mu.push_back(2);

    mv.push_back(0);
    mv.push_back(0);
    mv.push_back(0);
    mv.push_back(1);
    mv.push_back(1);
    mv.push_back(1);

    // Initialize control points.
    for (auto i = 0; i < n_u; i++)
        mc.push_back(glm::vec3(i, 0, 0));

    mc.push_back(glm::vec3(0, 1, 0));
    mc.push_back(glm::vec3(1, 1, 2));
    mc.push_back(glm::vec3(2, 1, 2));
    mc.push_back(glm::vec3(3, 1, 0));

    for (auto i = 0; i < n_u; i++)
        mc.push_back(glm::vec3(i, 2, 0));

    // Alternatively, place the points in a two-dimensional matrix.
    makeBiquadraticSurface();
    createBuffers();
}

SplineSurface::SplineSurface(Renderer* renderer,const PointCloud& terrain,int columns,int rows) : Mesh(renderer) // terain sample
{
    n_u = columns;
    n_v = rows;
    d_u = 2;
    d_v = 2;

    mc = sampleTerrainControlPoints(terrain, columns, rows);

    mu = generateKnotVector(n_u);
    mv = generateKnotVector(n_v);

    makeBiquadraticSurface();
    createBuffers();
}

void SplineSurface::makeBiquadraticSurface()
{
    mVertices.clear();
    mIndices.clear();

    float h = 0.1f; // Spacing
    // Use the knot vector to compute the number of intervals in each parameter.
    // Number of intervals in the u direction: nv_u = (u[n_u] - u[d_u]) / h
    // (for clamped knot vectors).
    // Number of intervals in the v direction: nv_v = (v[n_v] - v[d_v]) / h
    // Number of points computed = 1 + number of intervals.
    int nu = static_cast<int>(std::round((mu[n_u] - mu[d_u]) / h)) + 1;/* Number of points in the u direction */;
    int nv = static_cast<int>(std::round((mv[n_v] - mv[d_v]) / h)) + 1 /* Number of points in the v direction */;

    for (int i = 0; i < nv; i++)
    {
        for (int j = 0; j < nu; j++)
        {
            auto u = j * h;
            auto v = i * h;

            auto my_u = findKnotInterval(mu, d_u, n_u, u);
            auto my_v = findKnotInterval(mv, d_v, n_v, v);

            auto koeff_par = B2(u, v, my_u, my_v);

            // Coefficients of the three quadratic basis functions.
            glm::vec3 p0 = evaluateBiquadratic(my_u, my_v,koeff_par.first, koeff_par.second);

            Vertex vertex{};
            vertex.position = glm::vec3(p0.x, p0.z, p0.y); // y is up so swich y and z
            mVertices.push_back(vertex);
        }
    }
    // Compute indices and write the index array (for regular triangulation).
    //
    // 4------3
    // | \ |
    // | \ |
    // 1------2
    //
    for (int j = 0; j < nv - 1; j++)
    {
        for (int i = 0; i < nu - 1; i++)
        {
            uint32_t a = j * nu + i;
            uint32_t b = a + 1;
            uint32_t c = a + nu;
            uint32_t d = c + 1;

            // First triangle: a, c, b
            mIndices.push_back(a);
            mIndices.push_back(c);
            mIndices.push_back(b);

            // Second triangle: b, c, d
            mIndices.push_back(b);
            mIndices.push_back(c);
            mIndices.push_back(d);
        }
    }

    // calculate normals for phongshader
    for (auto& vertex : mVertices)
    vertex.color = glm::vec3(0.0f);

    for (std::size_t i = 0; i < mIndices.size(); i += 3)
    {
        auto& a = mVertices[mIndices[i]];
        auto& b = mVertices[mIndices[i + 1]];
        auto& c = mVertices[mIndices[i + 2]];

        glm::vec3 normal = glm::cross(b.position - a.position,c.position - a.position);

        a.color += normal;
        b.color += normal;
        c.color += normal;
    }

    for (auto& vertex : mVertices)
    {
        float length = glm::length(vertex.color);
        if (length > 0.00001f)vertex.color = vertex.color / length;
        else vertex.color = glm::vec3(0, 1, 0);
    }
}

std::pair<glm::vec3, glm::vec3> SplineSurface::B2(float tu, float tv,int my_u, int my_v)
{
    glm::vec3 Bv;
    glm::vec3 Bu;
    // Compute the B-spline coefficients according to this scheme.
    // See Example 12.2.1, Section 5.6.1, and Figure 5.17.
    //
    //                         1
    //                  /             \
    //              1 - w11           w11
    //              /     \           /     \
    //         1 - w12    w12     1 - w22    w22
    //             |        \       /         |
    //        B_(my-2),2    B_(my-1),2      B_my,2
    //
    //
    // B_(my-2),2 = (1 - w11) * (1 - w12)
    // B_(my-1),2 = (1 - w11) * w12 + w11 * (1 - w22)
    // B_my,2     = w11 * w22
    //
    // mu/v = knot vector   tu/v = parameter    my = interval  Bu/v = weights

    float w11u = (tu - mu[my_u]) / (mu[my_u + 1] - mu[my_u]);

    float w12u = (tu - mu[my_u - 1]) / (mu[my_u + 1] - mu[my_u - 1]);

    float w22u = (tu - mu[my_u]) / (mu[my_u + 2] - mu[my_u]);

    Bu.x = (1.0f - w11u) * (1.0f - w12u);
    Bu.y = (1.0f - w11u) * w12u + w11u * (1.0f - w22u);
    Bu.z = w11u * w22u;


    float w11v = (tv - mv[my_v]) / (mv[my_v + 1] - mv[my_v]);

    float w12v = (tv - mv[my_v - 1]) / (mv[my_v + 1] - mv[my_v - 1]);

    float w22v = (tv - mv[my_v]) / (mv[my_v + 2] - mv[my_v]);

    Bv.x = (1.0f - w11v) * (1.0f - w12v);
    Bv.y = (1.0f - w11v) * w12v + w11v * (1.0f - w22v);
    Bv.z = w11v * w22v;

    return std::pair<glm::vec3, glm::vec3>(Bu, Bv);
}

// Evaluates a point on the tensor-product surface, given the B-spline
// coefficients in each parameter. B2 must therefore have been called first.
glm::vec3 SplineSurface::evaluateBiquadratic(int my_u, int my_v, glm::vec3 bu, glm::vec3 bv)
{
    // The i direction corresponds to u.
    // The j direction corresponds to v.
    glm::vec3 r{0.0f, 0.0f, 0.0f}; // Result
    float w[3][3];
    // Compute the outer product:
    // all B-spline coefficients * control points.
    for (int j = 0; j < 3; j++)
    {
        for (int i = 0; i < 3; i++)
        {
            float weight = bu[i] * bv[j];

            int column = my_u - 2 + i;
            int row = my_v - 2 + j;

            int index = row * n_u + column;

            r += weight * mc[index];
        }
    }
    return r;
}

// find knot interval based on t
int SplineSurface::findKnotInterval(const std::vector<float>& knots,int degree,int controlPointCount,float t)
{
    int interval = controlPointCount - 1;
    while (t < knots[interval] && interval > degree) {

        interval--;
    }
    return interval;
}

std::vector<glm::vec3> SplineSurface::sampleTerrainControlPoints(const PointCloud& terrain, int columns,int rows) {
    const auto& vertices = terrain.getVertices();

    Physics physics;
    const auto& indices = terrain.getTriangleIndices();
    int currentTriangle = 0;


    glm::vec3 minimum = vertices.front().position;
    glm::vec3 maximum = minimum;


    for (const auto& vertex : vertices)
    {
        minimum = glm::min(minimum, vertex.position);
        maximum = glm::max(maximum, vertex.position);
    }

    float marginX = (maximum.x - minimum.x) * 0.1f;
    float marginZ = (maximum.z - minimum.z) * 0.1f;
    
    minimum.x += marginX;
    maximum.x -= marginX;

    minimum.z += marginZ;
    maximum.z -= marginZ;

    std::vector<glm::vec3> points;
    points.reserve(columns * rows);

    for (int row = 0; row < rows; ++row)
    {
        float fractionZ = static_cast<float>(row) / (rows - 1);
        float z = minimum.z + fractionZ * (maximum.z - minimum.z);

        for (int column = 0; column < columns; ++column)
        {
            float fractionX = static_cast<float>(column) / (columns - 1);
            float x = minimum.x + fractionX * (maximum.x - minimum.x);

            glm::vec3 samplePosition(x, 0.0f, z);

            int triangle = physics.findTriangle(terrain, samplePosition, currentTriangle);
            if (triangle == -1) return {};
            currentTriangle = triangle;

            const glm::vec3& A = vertices[indices[3 * triangle]].position;
            const glm::vec3& B = vertices[indices[3 * triangle + 1]].position;
            const glm::vec3& C = vertices[indices[3 * triangle + 2]].position;

            glm::vec2 a(A.x, A.z);
            glm::vec2 b(B.x, B.z);
            glm::vec2 c(C.x, C.z);
            glm::vec2 p(x, z);

            float area = physics.Cross(b - a, c - a);

            const float u = physics.Cross(b - p, c - p) / area;
            const float v = physics.Cross(c - p, a - p) / area;
            const float w = 1.0f - u - v;

            float height = u * A.y + v * B.y + w * C.y;

            points.push_back(glm::vec3(x, z, height));
        }
    }

    return points;
}
std::vector<float> SplineSurface::generateKnotVector(int points)
{
    std::vector<float> knots;

    knots.push_back(0);
    knots.push_back(0);
    knots.push_back(0);

    const int lastKnot = points - 2;

    for (int value = 1; value < lastKnot; ++value)
    {
        knots.push_back(static_cast<float>(value));
    }

    knots.push_back(static_cast<float>(lastKnot));
    knots.push_back(static_cast<float>(lastKnot));
    knots.push_back(static_cast<float>(lastKnot));

    return knots;
}