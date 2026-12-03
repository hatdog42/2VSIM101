#ifndef ENGINE_H
#define ENGINE_H

#include "Physics.h"
#include "Renderer.h"

class Terrain;
class GameObject;
class Mesh;
class PointCloud;
class Texture;

// Holds the meshes and textures for the scene
// Also holds the main Game Loop
class Engine
{
public:
    enum class Scene { SlidingBall, SplineSurface };

    Scene activeScene() const { return mActiveScene; }

    // Getting the instance of this class. This class is a singleton!
    static Engine* getInstance();

    // Main Game Loop update function
    void update();

    void loadTextures();
    void loadMeshes();
    void loadPointCloud();
    void loadScene();

    void setRenderer(Renderer *rendererIn);
    void setMainWindow(MainWindow *mainWindowIn);

    Terrain* mTerrain{ nullptr };

    GameObject* mPlayer{ nullptr };
    GameObject* mNPC{ nullptr };
    GameObject* mBall{ nullptr };

private:
    Engine();
    ~Engine() = default;

    // Delete copy constructor and assignment operator
    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    void readTexture(std::string textureName);
    void loadSlidingBallScene();
    void loadSplineScene();
    void placeBallOnTerrain(const glm::vec3& hitPosition, std::size_t triangleIndex);
    void updateSlidingBall(float deltaTime);
    void addFrictionTriangles(int triangle, int stepsLeft);
    void moveBall(GameObject* ball, glm::vec3& velocity,int& currentTriangle, float deltaTime);

    void showBallTrace();
    int mTraceMeshIndex = -1;
    
    Scene mActiveScene{Scene::SplineSurface}; // chose scene SlidingBall or SplineSurface

    Renderer* mRenderer{ nullptr };
    MainWindow* mMainWindow { nullptr };
    Physics* mPhysics{ nullptr };

    std::vector<Mesh*> mMeshes;
    std::vector<Texture*> mTextures;
    PointCloud* mPointCloud{ nullptr };

    glm::vec3 mBallVelocity{0.0f};
    int mCurrentBallTriangle{-1};
    std::unordered_set<int> mFrictionTriangles; //hash set     cant put the same triangle twice

    GameObject* mSecondBall{nullptr};
    glm::vec3 mSecondBallVelocity{0.0f};
    int mSecondBallTriangle{-1};

    GameObject* mObstacle{nullptr};

    float mTimeElapsed = 0.0f;
    std::vector<glm::vec3> mTracePoints;

    std::vector<GameObject*> mGameObjects; // Vector to the GameObjects

    Logger& mLogger; // Reference to the Logger, set in the constructor

    friend Renderer; // Allow Renderer to access private members of Engine, e.g. for loading textures and meshes
};

#endif // ENGINE_H
