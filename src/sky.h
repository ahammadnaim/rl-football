#include "raylib.h"
#include "rlgl.h"

#define SCREEN_W 1280
#define SCREEN_H 720

class sky
{
private:
    Shader cloudShader;
    int timeLoc, sunLoc;
    Mesh cube;
    Model skybox;
    Vector3 sunDir;

public:
    sky(/* args */);
    ~sky();
    void draw(Camera3D &camera);
};

