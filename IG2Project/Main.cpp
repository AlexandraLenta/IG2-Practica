#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include "IG2Project.h"

int main(int argc, char* argv[]){
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    IG2Project app;

    try{        
        app.initApp();
        app.getRoot()->startRendering();
    }
    catch (Ogre::Exception& e) {
        Ogre::LogManager::getSingleton().logMessage("An exception has occured: " + e.getFullDescription() + "\n");
    }

    app.closeApp();
    return 0;
}