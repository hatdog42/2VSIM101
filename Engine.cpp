#include "Engine.h"
#include "MainWindow.h"
#include "Texture.h"
#include "Renderer.h"
#include "Logger.h"
#include "PointCloud.h"
#include "Mesh.h"
#include "GameObject.h"
#include "Transform.h"
#include "Physics.h"
#include "SplineSurface.h"
#include <algorithm>
#include <chrono>

#include "SplineCurve.h"


Engine::Engine() :mLogger( Logger::getInstance() )
{}

void Engine::loadTextures()
{
    readTexture("green.png");
    readTexture("hund.bmp");
    readTexture("orange.jpg");
}

void Engine::readTexture(std::string textureName)
{
    // Texture update: - textures must be made before the Descriptor sets!
    mTextures.push_back(new Texture(textureName));
    mRenderer->createTextureImage(mTextures[mTextures.size()-1]);
    mRenderer->createTextureImageView(mTextures[mTextures.size()-1]);
    mRenderer->createTextureDescriptor(mTextures[mTextures.size()-1]);
}

void Engine::loadMeshes()
{
    if (mActiveScene == Scene::SlidingBall)
        mMeshes.push_back(new Mesh(mRenderer, Mesh::MeshType::OBJ, "Ball.obj"));
}

void Engine::loadPointCloud()
{
    const std::string filePath = std::string(PROJECT_SOURCE_PATH) + "/vertices.txt";

    PointCloud* pointCloud = new PointCloud();

    // Load the points and if successful convert them to renderable vertices
    if (!pointCloud->loadFromFile(filePath) || !pointCloud->prepareVertices())
    {
        delete pointCloud;
        LOGE("Could not load and prepare the point cloud");
        return;
    }

    if (!pointCloud->loadTriangulation(std::string(PROJECT_SOURCE_PATH) + "/triangulation.txt"))
    {
        delete pointCloud;
        LOGE("Could not load the terrain triangulation");
        return;
    }

    mPointCloud = pointCloud;
    mFrictionTriangles.clear();
    addFrictionTriangles(348582, 7);
    LOGP("Friction patch: %zu triangles", mFrictionTriangles.size());

    mRenderer->createPointCloudVertexBuffer(mPointCloud);
    LOGP("Point cloud ready with %zu points", mPointCloud->getPointCount());
}

void Engine::loadScene()
{
    mPlayer = nullptr;
    mNPC = nullptr;
    mTerrain = nullptr;
    mBall = nullptr;
    mBallVelocity = glm::vec3(0.0f);
    mCurrentBallTriangle = -1;

    switch (mActiveScene)
    {
    case Scene::SlidingBall:loadSlidingBallScene();
        break;
    case Scene::SplineSurface:loadSplineScene();
        break;
    }
}

void Engine::loadSplineScene()
{
    int meshIndex = static_cast<int>(mMeshes.size());
    mMeshes.push_back(new SplineSurface(mRenderer, *mPointCloud, 20, 20)); // chose constructor SplineSurface(mRenderer) or SplineSurface(mRenderer, *mPointCloud, 20, 20)

    auto* surface = new GameObject();
    surface->mMesh = meshIndex;
    surface->mTexture = 0;
    surface->mTransform = new Transform{};

    mGameObjects.push_back(surface);
}

void Engine::loadSlidingBallScene()
{
    if (!mPointCloud || mPointCloud->getTriangleIndices().empty()) return;

    mBall = new GameObject();
    mBall->mMesh = 0; // Ball.obj
    mBall->mTexture = 0;
    mBall->mTransform = new Transform{};

    if (mPointCloud && !mPointCloud->getTriangleIndices().empty())
    {
        const auto& vertices = mPointCloud->getVertices();
        const auto& indices = mPointCloud->getTriangleIndices();

        // start at the centre of a triangle halfway through the surface data
        const std::size_t first = indices.size() / 3 / 2 * 3 + 30;
        const glm::vec3& A = vertices[indices[first]].position;
        const glm::vec3& B = vertices[indices[first + 1]].position;
        const glm::vec3& C = vertices[indices[first + 2]].position;

        glm::vec3 normal = glm::cross(B - A, C - A);
        const float normalLength = glm::length(normal);
        normal = normalLength > 0.00001f ? normal / normalLength : glm::vec3(0, 1, 0);
        if (normal.y < 0.0f) normal = -normal;

        mBall->mTransform->scale = glm::vec3(0.2f);
        mBall->mTransform->position = (A + B + C) / 3.0f + 0.2f * normal; // put the ball on a triangle
        mCurrentBallTriangle = static_cast<int>(first / 3);
    }

    mGameObjects.push_back(mBall);

    auto* curve = new SplineCurve(mRenderer);
    curve->buildMesh(*mPointCloud);

    if (curve->getVertexCount() >= 2)
    {
        int curveMeshIndex = static_cast<int>(mMeshes.size());
        mMeshes.push_back(curve);

        auto* curveObject = new GameObject();
        curveObject->mMesh = curveMeshIndex;
        curveObject->mTexture = 0;
        curveObject->mIsCurve = true;
        curveObject->mTransform = new Transform{};

        mGameObjects.push_back(curveObject);
    }
    else
    {
        delete curve;
    }
}

// Main Game Loop function
// called every frame
void Engine::update()
{
    // Compute delta time (seconds) between frames
    static auto lastTime = std::chrono::high_resolution_clock::now();
    auto now = std::chrono::high_resolution_clock::now();
    float deltaTime = std::chrono::duration<float>(now - lastTime).count();
    // Clamp very large delta times (e.g. when debugging or after a pause)
    if (deltaTime > 0.5f) deltaTime = 0.5f;
	lastTime = now; // Update lastTime for the next frame

    // 1. get input from mouse and keyboard
    mMainWindow->handleInput(deltaTime);

    if (mActiveScene == Scene::SlidingBall) updateSlidingBall(deltaTime);

    // 2. call the renderer to draw a frame
    mRenderer->update();
}
void Engine::placeBallOnTerrain(const glm::vec3& hitPosition,std::size_t triangleIndex)
{
    if (!mBall || !mPointCloud) return;

    const auto& indices = mPointCloud->getTriangleIndices();
    const auto& vertices = mPointCloud->getVertices();
    if (triangleIndex >= indices.size() / 3) return;

    const std::size_t first = triangleIndex * 3;
    const glm::vec3& a = vertices[indices[first]].position;
    const glm::vec3& b = vertices[indices[first + 1]].position;
    const glm::vec3& c = vertices[indices[first + 2]].position;

    auto& ball = *mBall->mTransform;
    ball.position = hitPosition;
    mBallVelocity = glm::vec3(0.0f);
    mCurrentBallTriangle = static_cast<int>(triangleIndex);

    Physics physics;
    physics.ChangeTriangle(ball.position, mBallVelocity, ball.scale.x, a, b, c);
}
void Engine::updateSlidingBall(float deltaTime)
{
    Physics physics;
    glm::vec3& position = mBall->mTransform->position;

    int triangle = physics.findTriangle(*mPointCloud, position, mCurrentBallTriangle);

    mCurrentBallTriangle = triangle;

    if (triangle != -1)
    {
        const auto& vertices = mPointCloud->getVertices();
        const auto& indices = mPointCloud->getTriangleIndices();

        const glm::vec3& A = vertices[indices[3 * triangle]].position;
        const glm::vec3& B = vertices[indices[3 * triangle + 1]].position;
        const glm::vec3& C = vertices[indices[3 * triangle + 2]].position;

        glm::vec3 acceleration = physics.calculateSlidingAcceleration(A, B, C);

        if (mFrictionTriangles.count(triangle) > 0) physics.moveWithFriction(position, mBallVelocity, acceleration, deltaTime);
        else physics.Move(position, mBallVelocity, acceleration, deltaTime);

        int newTriangle = physics.findTriangle(*mPointCloud, position, mCurrentBallTriangle);
        mCurrentBallTriangle = newTriangle;

        if (newTriangle != -1)
        {
            const glm::vec3& newA = vertices[indices[3 * newTriangle]].position;
            const glm::vec3& newB = vertices[indices[3 * newTriangle + 1]].position;
            const glm::vec3& newC = vertices[indices[3 * newTriangle + 2]].position;

            physics.ChangeTriangle(position,mBallVelocity,mBall->mTransform->scale.x,newA, newB, newC);
        }
    }
}
void Engine::addFrictionTriangles(int triangle, int stepsLeft)
{
    const auto& neighbours = mPointCloud->getNeighbours();
    if (triangle < 0 || triangle >= static_cast<int>(neighbours.size())) return;

    mFrictionTriangles.insert(triangle);

    if (stepsLeft <= 0) return;

    for (int neighbour : neighbours[triangle])addFrictionTriangles(neighbour, stepsLeft - 1);
}

Engine* Engine::getInstance()
{
    static Engine mInstance;
    return &mInstance;
}

void Engine::setRenderer(Renderer *rendererIn)
{
    mRenderer = rendererIn;
}

void Engine::setMainWindow(MainWindow *mainWindowIn)
{
        mMainWindow = mainWindowIn;
}
