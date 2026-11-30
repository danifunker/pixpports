// irrtest: a textured, lit, spinning cube and a sphere, drawn by the driver named on the command line.
// Part of pixpports (the ports for PiXPSP1); zlib licence, as Irrlicht.

#include <irrlicht.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

using namespace irr;

int main(int argc, char **argv)
{
    video::E_DRIVER_TYPE type = video::EDT_DIRECT3D8;
    const char *name = argc > 1 ? argv[1] : "d3d8";
    u32 seconds = argc > 2 ? (u32)atoi(argv[2]) : 15;

    if (!strcmp(name, "opengl")) type = video::EDT_OPENGL;
    else if (!strcmp(name, "software")) type = video::EDT_SOFTWARE;
    else if (!strcmp(name, "burnings")) type = video::EDT_BURNINGSVIDEO;
    else if (strcmp(name, "d3d8")) { printf("usage: irrtest [d3d8|opengl|software|burnings] [seconds]\n"); return 1; }

    IrrlichtDevice *device = createDevice(type, core::dimension2d<u32>(320, 240), 16, false, false, false, 0);
    if (!device) { printf("createDevice(%s) failed\n", name); return 1; }

    video::IVideoDriver *driver = device->getVideoDriver();
    scene::ISceneManager *smgr = device->getSceneManager();
    printf("driver: %ls\n", driver->getName());
    device->setWindowCaption(L"irrtest");

    // a checkerboard texture made here: no file is read
    video::IImage *image = driver->createImage(video::ECF_A8R8G8B8, core::dimension2d<u32>(64, 64));
    for (u32 y = 0; y < 64; y++)
        for (u32 x = 0; x < 64; x++)
            image->setPixel(x, y, ((x / 8 + y / 8) & 1) ? video::SColor(255, 255, 200, 40) : video::SColor(255, 40, 80, 200));
    video::ITexture *texture = driver->addTexture("checker", image);
    image->drop();

    scene::ISceneNode *cube = smgr->addCubeSceneNode(10.0f);
    cube->setMaterialTexture(0, texture);
    cube->setMaterialFlag(video::EMF_LIGHTING, true);
    scene::ISceneNodeAnimator *spin = smgr->createRotationAnimator(core::vector3df(0.3f, 0.6f, 0.1f));
    cube->addAnimator(spin);
    spin->drop();

    // a sphere that passes through the cube: the depth buffer decides what is seen
    scene::ISceneNode *sphere = smgr->addSphereSceneNode(4.0f, 16);
    sphere->setMaterialTexture(0, texture);
    sphere->setMaterialFlag(video::EMF_LIGHTING, true);
    scene::ISceneNodeAnimator *fly = smgr->createFlyStraightAnimator(core::vector3df(-14, 0, 0), core::vector3df(14, 0, 0), 4000, true, true);
    sphere->addAnimator(fly);
    fly->drop();

    smgr->addLightSceneNode(0, core::vector3df(-20, 25, -25), video::SColorf(1.0f, 1.0f, 1.0f), 80.0f);
    smgr->setAmbientLight(video::SColorf(0.25f, 0.25f, 0.25f));
    smgr->addCameraSceneNode(0, core::vector3df(0, 12, -24), core::vector3df(0, 0, 0));

    u32 start = device->getTimer()->getRealTime(), frames = 0;
    while (device->run() && device->getTimer()->getRealTime() - start < seconds * 1000) {
        driver->beginScene(true, true, video::SColor(255, 100, 140, 180));
        smgr->drawAll();
        driver->endScene();
        frames++;
    }

    u32 ms = device->getTimer()->getRealTime() - start;
    printf("%lu frames in %lu ms: %lu.%02lu frames a second\n", (unsigned long)frames, (unsigned long)ms,
           (unsigned long)(ms ? frames * 1000 / ms : 0), (unsigned long)(ms ? (frames * 100000 / ms) % 100 : 0));
    device->drop();
    return 0;
}
