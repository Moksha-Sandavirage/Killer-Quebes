//G21363582 Moksha Gaming Concepts

#include <TL-Engine.h>
#include <cmath>
using namespace tle;

// Constants
const float kSpeed = 10.f;
const int kNumBlocks = 10;
const int kNumRows = 2;
const float kBlockWidth = 10.0f;
const float kGapSize = 3.0f;
const float kBlockZ = 120.0f;
const float kBlockY = 0.0f;
const float kBlockRadius = 5.0f;

const float kMarbleRadius = 2.0f;

const float kBarrierX = 60.0f;
const int kNumBarriers = 8;
const float kBarrierSpacing = 20.0f;

const float kAimRotationSpeed = 15.0f;
const float kMaxAimAngle = 60.0f;

const float kBlockMoveSpeed = 2.0f;
const float kWobbleSpeed = 2.0f;
const float kWobbleAmplitude = 2.0f;

// Enums for game state & block state
enum GameState { READY, FIRING, CONTACT, OVER };
enum BlockState { NORMAL, HIT_ONCE, DEAD };

// Game data
struct GameData
{
    GameState currentState;
    BlockState blockStates[kNumRows][kNumBlocks];
    IModel* blocks[kNumRows][kNumBlocks];
    float blockInitialY[kNumRows][kNumBlocks]; //initial Y for wobble effect
    IModel* leftBarriers[kNumBarriers];
    IModel* rightBarriers[kNumBarriers];
    IModel* marble;
    IModel* block;
    IModel* floor;
    IModel* arrow;
    IModel* skybox;
    IModel* dummyModel; 
    IFont* font;
    float marbleVelocityX;
    float marbleVelocityZ;
    float dummyRotation;
    float blockMovement;
    float wobbleTime;
};

// Functions
bool SphereToBoxCollision(IModel* sphere, IModel* box, float sphereRadius);
void ResetMarble(GameData& game);
int CountHitBlocks(const GameData& game);
void InitializeGame(I3DEngine* engine, GameData& game);

void HandleReadyState(I3DEngine* engine, GameData& game, float frameTime);
void HandleFiringState(I3DEngine* engine, GameData& game, float frameTime);
void HandleContactState(GameData& game);
void HandleOverState(const GameData& game);

void UpdateAiming(I3DEngine* engine, GameData& game, float frameTime);
void UpdateBlockPositions(GameData& game, float frameTime);

bool CheckBlockCollisions(GameData& game);
bool CheckBarrierCollisions(GameData& game);

// Sphere-to-box collision detection
bool SphereToBoxCollision(IModel* sphere, IModel* box, float sphereRadius)
{
    float sphereX = sphere->GetX();
    float sphereZ = sphere->GetZ();
    float boxX = box->GetX();
    float boxZ = box->GetZ();

    float boxHalfWidth = kBlockWidth / 2.0f;
    float boxHalfDepth = kBlockWidth / 2.0f;

    // Find closest point on box to sphere center
    float closestX = sphereX;
    if (sphereX < boxX - boxHalfWidth) closestX = boxX - boxHalfWidth;
    else if (sphereX > boxX + boxHalfWidth) closestX = boxX + boxHalfWidth;

    float closestZ = sphereZ;
    if (sphereZ < boxZ - boxHalfDepth) closestZ = boxZ - boxHalfDepth;
    else if (sphereZ > boxZ + boxHalfDepth) closestZ = boxZ + boxHalfDepth;

    // Check if distance from closest point to sphere center is less than radius
    float dx = sphereX - closestX;
    float dz = sphereZ - closestZ;
    float distanceSq = dx * dx + dz * dz;

    return distanceSq < (sphereRadius * sphereRadius);
}

// Reset marble to starting position
void ResetMarble(GameData& game)
{
    game.marble->SetPosition(0, 2, 0);
    game.marble->RotateY(game.dummyRotation);
    game.marbleVelocityX = 0.0f;
    game.marbleVelocityZ = 0.0f;
}

// Count total destroyed blocks
int CountHitBlocks(const GameData& game)
{
    int count = 0;
    for (int row = 0; row < kNumRows; row++)
    {
        for (int i = 0; i < kNumBlocks; i++)
        {
            if (game.blockStates[row][i] == DEAD)
            {
                count++;
            }
        }
    }
    return count;
}

// Initialize game data and scene
void InitializeGame(I3DEngine* engine, GameData& game)
{
    // Set initial game state
    game.currentState = READY;
    game.marbleVelocityX = 0.0f;
    game.marbleVelocityZ = 0.0f;
    game.dummyRotation = 0.0f;
    game.blockMovement = 0.0f;
    game.wobbleTime = 0.0f;

    game.font = engine->LoadFont("Algerian", 30);

    // Load all meshes
    IMesh* floorMesh = engine->LoadMesh("Floor.x");
    IMesh* skyboxMesh = engine->LoadMesh("Skybox_Hell.x");
    IMesh* blockMesh = engine->LoadMesh("Cube.x");
    IMesh* marbleMesh = engine->LoadMesh("Sphere.x");
    IMesh* arrowMesh = engine->LoadMesh("Arrow.x");
    IMesh* barrierMesh = engine->LoadMesh("Barrier.x");
    IMesh* dummyMesh = engine->LoadMesh("Dummy.x");

    // Create scene objects
    IModel* floor = floorMesh->CreateModel(0, -100, 0);
    IModel* skybox = skyboxMesh->CreateModel(0, -1000, 0);

    game.dummyModel = dummyMesh->CreateModel(0, 0, 0);
    game.marble = marbleMesh->CreateModel(0, 2, 0);
    game.marble->SetSkin("Neptune.jpg");

    game.floor = floorMesh->CreateModel(0, -100, 0);
    game.floor->SetSkin("rough_mud.jpg");

    game.skybox = skyboxMesh->CreateModel(0, -1000, 0);

    // attach arrow to dummy for aiming
    game.arrow = arrowMesh->CreateModel(0, 0, -25);
    game.arrow->AttachToParent(game.dummyModel);
    game.arrow->SetSkin("CueWood.jpg");
    game.arrow->Scale(1.0f);

    // Calculate block grid positioning
    float totalWidth = (kNumBlocks * kBlockWidth) + ((kNumBlocks - 1) * kGapSize);
    float startX = -(totalWidth / 2.0f) + (kBlockWidth / 2.0f);

    // blocks in grid
    for (int row = 0; row < kNumRows; row++)
    {
        for (int i = 0; i < kNumBlocks; i++)
        {
            float xPos = startX + (i * (kBlockWidth + kGapSize));
            float zPos = kBlockZ + (row * 15.0f);
            game.blocks[row][i] = blockMesh->CreateModel(xPos, kBlockY, zPos);
            game.blockInitialY[row][i] = kBlockY;
            game.blockStates[row][i] = NORMAL;
            game.blocks[row][i]->SetSkin("tiles_green.jpg");
        }
    }

    // side barriers
    for (int i = 0; i < kNumBarriers; i++)
    {
        float zPos = i * kBarrierSpacing;

        game.leftBarriers[i] = barrierMesh->CreateModel(-kBarrierX, 0, zPos);
        if (i >= 4)
        {
            game.leftBarriers[i]->SetSkin("barrier2.jpg");
        }

        game.rightBarriers[i] = barrierMesh->CreateModel(kBarrierX, 0, zPos);
        if (i >= 4)
        {
            game.rightBarriers[i]->SetSkin("barrier2.jpg");
        }
    }
}

// Update blocks
void UpdateBlockPositions(GameData& game, float frameTime)
{
    float movement = kBlockMoveSpeed * frameTime;
    game.blockMovement += movement;
    game.wobbleTime += frameTime;

    for (int row = 0; row < kNumRows; row++)
    {
        for (int i = 0; i < kNumBlocks; i++)
        {
            if (game.blockStates[row][i] != DEAD)
            {
                // Move blocks toward player
                game.blocks[row][i]->MoveZ(-movement);

                // wobble effect
                float phaseOffset = row * 3.14159f;
                float wobbleOffset = sin(game.wobbleTime * kWobbleSpeed + phaseOffset) * kWobbleAmplitude;
                game.blocks[row][i]->SetY(game.blockInitialY[row][i] + wobbleOffset);
            }
        }
    }
}

// Handle aiming
void UpdateAiming(I3DEngine* engine, GameData& game, float frameTime)
{
    
    float rotationAmount = kAimRotationSpeed * frameTime;

    if (engine->KeyHeld(Key_Z))
    {
        game.dummyRotation -= rotationAmount;
        if (game.dummyRotation < -kMaxAimAngle)
        {
            game.dummyRotation = -kMaxAimAngle;
        }
        game.dummyModel->RotateY(-rotationAmount);
    }
    else if (engine->KeyHeld(Key_X))
    {
        game.dummyRotation += rotationAmount;
        if (game.dummyRotation > kMaxAimAngle)
        {
            game.dummyRotation = kMaxAimAngle;
        }
        game.dummyModel->RotateY(rotationAmount);
    }
}

// READY state
void HandleReadyState(I3DEngine* engine, GameData& game, float frameTime)
{
    game.font->Draw("Press SPACE to fire!\nUse Z/X to aim.", 200, 30, kWhite);

    UpdateAiming(engine, game, frameTime);
    UpdateBlockPositions(game, frameTime);

    // Fire marble
    if (engine->KeyHit(Key_Space))
    {
        game.marble->RotateY(game.dummyRotation);
        float angleRad = game.dummyRotation * 3.14159f / 180.0f;
        game.marbleVelocityX = sin(angleRad) * 50.0f * kSpeed;
        game.marbleVelocityZ = cos(angleRad) * 50.0f * kSpeed;
        game.currentState = FIRING;
    }
}

// Check collisions between marble and blocks
bool CheckBlockCollisions(GameData& game)
{
    for (int row = 0; row < kNumRows; row++)
    {
        for (int i = 0; i < kNumBlocks; i++)
        {
            if (game.blockStates[row][i] != DEAD)
            {
                if (SphereToBoxCollision(game.marble, game.blocks[row][i], kMarbleRadius))
                {
                    float blockX = game.blocks[row][i]->GetX();
                    float blockZ = game.blocks[row][i]->GetZ();
                    float marbleX = game.marble->GetX();
                    float marbleZ = game.marble->GetZ();

                    float dx = marbleX - blockX;
                    float dz = marbleZ - blockZ;

                    // Bounce marble based on collision side
                    if (abs(dx) > abs(dz))
                    {
                        game.marbleVelocityX = -game.marbleVelocityX;
                    }
                    else
                    {
                        game.marbleVelocityZ = -game.marbleVelocityZ;
                    }

                    // Update block state based on current state
                    switch (game.blockStates[row][i])
                    {
                    case NORMAL:
                        game.blocks[row][i]->SetSkin("tiles_red.jpg");
                        game.blockStates[row][i] = HIT_ONCE;
                        break;

                    case HIT_ONCE:
                        game.blocks[row][i]->SetPosition(9999, 9999, 9999);
                        game.blockStates[row][i] = DEAD;
                        break;

                    default:
                        break;
                    }

                    return true;
                }
            }
        }
    }
    return false;
}

// Check collisions between marble and side barriers
bool CheckBarrierCollisions(GameData& game)
{
    for (int i = 0; i < kNumBarriers; i++)
    {
        if (SphereToBoxCollision(game.marble, game.leftBarriers[i], kMarbleRadius))
        {
            game.marbleVelocityX = -game.marbleVelocityX;
            return true;
        }

        if (SphereToBoxCollision(game.marble, game.rightBarriers[i], kMarbleRadius))
        {
            game.marbleVelocityX = -game.marbleVelocityX;
            return true;
        }
    }
    return false;
}

// FIRING state
void HandleFiringState(I3DEngine* engine, GameData& game, float frameTime)
{
    game.font->Draw("Firing! Use Z/X to aim next shot.", 200, 30, kWhite);

    UpdateAiming(engine, game, frameTime);
    UpdateBlockPositions(game, frameTime);

    //Move marble
    game.marble->MoveX(game.marbleVelocityX * frameTime);
    game.marble->MoveZ(game.marbleVelocityZ * frameTime);

    // Check if marble is out of bounds
    if (game.marble->GetZ() > kBlockZ + 20.0f || game.marble->GetZ() < 0.0f)
    {
        ResetMarble(game);
        game.currentState = READY;
        return;
    }

    // Check for collisions
    bool collisionDetected = CheckBlockCollisions(game);

    if (!collisionDetected)
    {
        collisionDetected = CheckBarrierCollisions(game);
    }

    if (collisionDetected)
    {
        game.currentState = CONTACT;
    }
}

// CONTACT state
void HandleContactState(GameData& game)
{
    int hitCount = CountHitBlocks(game);

    // Check win condition
    if (hitCount >= kNumBlocks * kNumRows)
    {
        game.marble->SetSkin("Mars.jpg");
        game.currentState = OVER;
    }
    else
    {
        game.currentState = FIRING;
    }
}

// OVER state
void HandleOverState(const GameData& game)
{
    game.font->Draw("GAME OVER! All blocks destroyed!", 200, 300, kGreen);
    game.font->Draw("Press ESC to quit.", 300, 350, kWhite);
}

void main()
{
    // Initialize engine
    I3DEngine* myEngine = New3DEngine(kTLX);
    myEngine->StartWindowed();
    myEngine->SetWindowCaption("Killer Quebes!");
    myEngine->AddMediaFolder("C:\\Users\\Moksha\\Desktop\\ucl_modules\\GamingConcepts\\Tl-engine\\sem1gaming\\Media");

    // Setup camera
    ICamera* myCamera = myEngine->CreateCamera(kManual);
    myCamera->SetPosition(0, 30, -70);
    myCamera->RotateX(15);

    GameData game;
    InitializeGame(myEngine, game);

    // game loop
    while (myEngine->IsRunning())
    {
        myEngine->DrawScene();
        float frameTime = myEngine->Timer();

        if (myEngine->KeyHit(Key_Escape))
        {
            myEngine->Stop();
        }

        // current game state
        switch (game.currentState)
        {
        case READY:
            HandleReadyState(myEngine, game, frameTime);
            break;

        case FIRING:
            HandleFiringState(myEngine, game, frameTime);
            break;

        case CONTACT:
            HandleContactState(game);
            break;

        case OVER:
            HandleOverState(game);
            break;
        }
    }

    myEngine->Delete();
}