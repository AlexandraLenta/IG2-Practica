#ifndef __IG2PROJECT_H__
#define __IG2PROJECT_H__

#include <OgreApplicationContext.h>
#include <OgreSceneManager.h>
#include <OgreRTShaderSystem.h>       
#include <OgreSceneNode.h>
#include <OgreTrays.h>
#include <OgreCameraMan.h>
#include <OgreEntity.h>
#include <OgreInput.h>
#include <OgreMeshManager.h>
#include <sstream>
#include <iostream>
#include <string>
#include <OgreWindowEventUtilities.h>
#include <SDL_keycode.h>

class Player;
class Labyrinth;
class Character;
class SpecialVillain;
class GameInfoOverlay;
class AnimatedSinbad;
class Bomb;

static const std::string MAP_NAME = "../../IG2Project/IG2Project/IG2Media/stage1b.txt";

class IG2Project: public OgreBites::ApplicationContext, OgreBites::InputListener {

public:
    explicit IG2Project() : OgreBites::ApplicationContext("IG2Project") {};
    virtual ~IG2Project() {};

    Character* createPlayer(Ogre::Vector3 position);

    void updateInfo();
    void endGame();

    GameInfoOverlay* getInfoOverlay() const;

protected:
    virtual bool keyPressed(const OgreBites::KeyboardEvent& evt);
    virtual void frameRendered(const Ogre::FrameEvent& evt);
    virtual void setup();
    virtual void shutdown();
    virtual void setupScene();

    AnimatedSinbad* _introAnimation = nullptr;
    Player* _player = nullptr;
    Labyrinth* _labyrinth = nullptr;
    Bomb* _bomb = nullptr;
    SpecialVillain* _villain = nullptr;
    GameInfoOverlay* _infoOverlay = nullptr;

    Ogre::SceneManager* mSM = nullptr;
    OgreBites::TrayManager* mTrayMgr = nullptr;

    Ogre::SceneNode* mCamNode = nullptr;
    OgreBites::CameraMan* mCamMgr = nullptr;

    Ogre::SceneNode* _sphereNode = nullptr;
    Ogre::SceneNode* _introFloorNode = nullptr;

    std::string _floorMaterial;
    Ogre::Plane _skyPlane;

    Ogre::SceneNode* _introLightNode = nullptr;

private:
    const int LABYRINTH_DISTANCE_Y = 400;
    const std::pair<int, int> INTRO_FLOOR_SIZE = { 150, 75 };
    const std::string INTRO_FLOOR_NAME = "intro_floor";
    const Ogre::Vector3 SPHERE_POS = { 0, 5, -20 };
    const Ogre::Vector3 SPHERE_SCALE = { 0.05, 0.05, 0.05 };

    void setupIntro();
    void setupLabyrinth();
    void createOverlay();
    void createCamera();
    void createLights();
    void createEnvironment();
    void createMap();
    void createLabyrinthFloor();
    void setLabyrinthCamera();
    void startLabyrinth();
};

#endif