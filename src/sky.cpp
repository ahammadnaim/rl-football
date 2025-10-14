#include "sky.h"

sky::sky(/* args */)
{

    cloudShader = LoadShader("src/cloud.vs", "src/cloud.fs");
    timeLoc = GetShaderLocation(cloudShader, "uTime");
    sunLoc = GetShaderLocation(cloudShader, "uSunDir");

    // Skybox mesh (cube)
    cube = GenMeshCube(50.0f, 50.0f, 50.0f);
    skybox = LoadModelFromMesh(cube);
    skybox.materials[0].shader = cloudShader;

    Vector3 sunDir = {0.5f, 0.8f, 0.3f};
}

sky::~sky()
{
    UnloadModel(skybox);
    UnloadShader(cloudShader);
}
void sky::draw(Camera3D &camera)
{
    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    float t = GetTime();
    SetShaderValue(cloudShader, timeLoc, &t, SHADER_UNIFORM_FLOAT);
    SetShaderValue(cloudShader, sunLoc, &sunDir, SHADER_UNIFORM_VEC3);

    DrawModel(skybox, (Vector3){0, 0, 0}, 1.0f, WHITE);

    rlEnableBackfaceCulling();
    rlEnableDepthMask();
}
