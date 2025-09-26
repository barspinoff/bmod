#include "game_engine.h"
#include "helper_functions.h"
#include "sound_manager.h"
#include "sound_emitter.h"
#include <QAction>
#include <QMenu>
#include <QSettings>

// Game Frame
#include <QFrame>


//------------------------------------------------------------------------------
// Class constructor
//------------------------------------------------------------------------------
GameEngine::GameEngine() : QWidget()
{
    // Engine variables
    mRoot                 = NULL;
    mWindow               = NULL;

    // Scene variables
    mSceneManager         = NULL;
    mCamera               = NULL;
    mCameraNode           = NULL;
    mViewport             = NULL;
    mRaySceneQuery        = NULL;

    // Game variables
    mMovementMode         = MovementMode_Fly;
    mMoveDirection        = Ogre::Vector3::ZERO;
    mMoveSpeed            = 55.0f;
    mRotateSpeed          = 0.13f;

    mCameraLookAtPoint    = Ogre::Vector3::ZERO;
    mMoveCamera           = false;
    mZoomCamera           = false;
    mMouseLook            = false;
    mMouseDrag            = false;
    mCameraRadius         = 100;
    mCameraYaw            = 0;
    mCameraPitch          = 0.2;
    mCameraMode           = FirstPersonShooter;
    mMouseLookClickPoint  = QPoint(0, 0);  

    this->setMouseTracking(true);   // Probably not needed anymore.
    this->setAcceptDrops(true);

}

void GameEngine::slotChangeCameraMode()
{
    if (mCameraMode == MouseBased)
    {
        mCameraMode = FirstPersonShooter;
    }
    else
    {
        mCameraMode = MouseBased;
        mCameraLookAtPoint = mCameraNode->getPosition() - (mCameraRadius * mCameraNode->getOrientation().zAxis());
        mCameraYaw = mCameraNode->getOrientation().getYaw().valueRadians();
        mCameraPitch = -mCameraNode->getOrientation().getPitch().valueRadians();
    }
}

//------------------------------------------------------------------------------
// Class destructor
//------------------------------------------------------------------------------
GameEngine::~GameEngine()
{
    // Need to manually destroy ray query, not cleaned up by Ogre
    if (mRaySceneQuery)
    {
        mSceneManager->destroyQuery(mRaySceneQuery);
        mRaySceneQuery = NULL;
    }    

    delete mManipulator;
}


//------------------------------------------------------------------------------
// Initialise all engine subsystems
//------------------------------------------------------------------------------
bool GameEngine::init()
{
    try
    {
        initRenderSystem();
        initScene();
        initWorldContent();

        mManipulator = new Manipulator(mSceneManager);
        #if 0 
            mOverlayFader->add3D(mManipulator->mTranslationManipulator);
        #endif

    }
    catch (Ogre::Exception)
    {
        // No need to log, ogre exceptions are automatically put in
        return false;
    }

    // Start our render loop
    startTimer(25);  // 25ms = 40Hz refresh

    createActions();
    this->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    return true;
}

bool GameEngine::createActions()
{
    actionLookAtSelectedSoundEmitter = new QAction("&Look at", this);
    actionLookAtSelectedSoundEmitter->setStatusTip("Set the camera to look at selected sound emitter");
    connect(actionLookAtSelectedSoundEmitter, SIGNAL(triggered()), this, SLOT(slotLookAtSelectedSoundEmitter()));
    
    actionDeleteSelectedSoundEmitter = new QAction("&Delete", this);
    actionDeleteSelectedSoundEmitter->setStatusTip("Delete the selected sound emitter");
    actionDeleteSelectedSoundEmitter->setShortcut(QKeySequence::Delete);
    connect(actionDeleteSelectedSoundEmitter, SIGNAL(triggered()), this, SLOT(slotDeleteSelectedSoundEmitter()));

    actionMove  = new QAction("Move",  this);
    actionMove->setCheckable(true);
    actionMove->trigger();
    actionRotate= new QAction("Rotate",this);
    actionRotate->setCheckable(true);
    groupManipulationModes = new QActionGroup(this);
    groupManipulationModes->addAction(actionMove);
    groupManipulationModes->addAction(actionRotate);
    connect(actionMove,   SIGNAL( triggered() ), this, SLOT( slotSetManipulationMove() ));
    connect(actionRotate, SIGNAL( triggered() ), this, SLOT( slotSetManipulationRotate() ));

    return true;
}


//------------------------------------------------------------------------------
// Initialise rendering sybsystem, drawing Ogre into Qt
//------------------------------------------------------------------------------
void GameEngine::initRenderSystem()
{
    Ogre::RenderSystem       *pRenderSystem  = NULL;
    Ogre::NameValuePairList   params;   
    
    mRoot = Ogre::Root::getSingletonPtr();

    params["parentWindowHandle"]    = Ogre::StringConverter::toString((size_t)this->parentWidget()->winId());
    params["externalWindowHandle"]  = Ogre::StringConverter::toString((size_t)this->winId());
    
#if defined Q_WS_WIN && defined DEBUG
    mRoot->loadPlugin("RenderSystem_Direct3D9_d"); 
#elif defined Q_WS_WIN && !defined DEBUG
    mRoot->loadPlugin("RenderSystem_Direct3D9"); 
#elif defined Q_WS_MAC
    mRoot->loadPlugin("RenderSystem_GL");
#endif

    // Get the render system, there will only ever be one render system available since we set it above
    pRenderSystem = *mRoot->getAvailableRenderers()->begin();

    pRenderSystem->setConfigOption("Video Mode", "1024 x 768 @ 32-bit colour");

    mRoot->setRenderSystem(pRenderSystem);

    // Initialise Ogre, but don't create a render window, we will do this ourselves
    mRoot->initialise(false);

    // Create a new window as a child of the parent handle in params
    mWindow = mRoot->createRenderWindow("Sandbox_GameWindow", 1024, 768, false, &params);

    // Set some attributes to prevent flickering to the widget background colour
    this->setAttribute(Qt::WA_PaintOnScreen);
    this->setAttribute(Qt::WA_NoSystemBackground);

    // Subscribe to frame updates (before and after render)
    mRoot->addFrameListener(this);
}


//------------------------------------------------------------------------------
//  Initialise scene, prepare world for content to be added
//------------------------------------------------------------------------------
void GameEngine::initScene()
{
    QString mediaPath = "media";
#if defined Q_WS_MAC
    mediaPath.prepend(macBundlePath().append("/Contents/Resources/"));
#endif
    
    Ogre::TextureManager::getSingleton().setDefaultNumMipmaps(5);
    Ogre::ResourceGroupManager::getSingleton().addResourceLocation(mediaPath.toStdString(), "FileSystem");
    Ogre::ResourceGroupManager::getSingleton().initialiseAllResourceGroups();
    
    mSceneManager   = mRoot->createSceneManager(Ogre::ST_GENERIC, "Default SceneManager");
    mCamera         = mSceneManager->createCamera("Camera");
    mCameraNode     = mSceneManager->getRootSceneNode()->createChildSceneNode("CameraNode");
    mViewport       = mWindow->addViewport(mCamera);
    mRaySceneQuery  = mSceneManager->createRayQuery(Ogre::Ray());
    
    mSceneManager->setAmbientLight(Ogre::ColourValue(0.15f, 0.15f, 0.15f));
    mSceneManager->setShadowTechnique(Ogre::SHADOWTYPE_STENCIL_ADDITIVE);

    mCamera->setNearClipDistance(CAMERA_HEIGHT - 1);
    mCamera->setAspectRatio((float)mViewport->getActualWidth() / (float)mViewport->getActualHeight());
    
    mCameraNode->setPosition(Ogre::Vector3(0, 10, 0));
    mCameraNode->setDirection(Ogre::Vector3::NEGATIVE_UNIT_Z);
    mCameraNode->setFixedYawAxis(true); 
    mCameraNode->attachObject(mCamera);

#if 0
    mOverlayFader = Ogre::OverlayManager::getSingleton().getByName("Sandbox/FullScreenFader");

    float alpha = 0.5;
    Ogre::Material         *tempMaterial = dynamic_cast<Ogre::Material*>(Ogre::MaterialManager::getSingleton().getByName("Sandbox/OverlayMaterial").getPointer());
    Ogre::Technique        *tempTechnique = tempMaterial->getBestTechnique();
    Ogre::Pass             *tempPass = tempTechnique->getPass(0); 
    Ogre::TextureUnitState *texUnitState = tempPass->getTextureUnitState(0);
    texUnitState->setAlphaOperation(Ogre::LBX_MODULATE, Ogre::LBS_MANUAL, Ogre::LBS_TEXTURE, alpha);
#endif 
}


//------------------------------------------------------------------------------
//  Initialise world content, the objects that make up the level
//------------------------------------------------------------------------------
void GameEngine::initWorldContent()
{
    Ogre::MeshManager  *pMeshManager   = NULL;
    Ogre::Entity       *pGroundEntity  = NULL;
    Ogre::Light        *pDropLight     = NULL;

    /*
        Create a plane for the base of the map
    */
    pMeshManager = Ogre::MeshManager::getSingletonPtr();
        
    pMeshManager->createPlane("ground", Ogre::ResourceGroupManager::DEFAULT_RESOURCE_GROUP_NAME, Ogre::Plane(Ogre::Vector3::UNIT_Y, 0), 1536, 1536, 1, 1, true, 1, 16, 16, Ogre::Vector3::UNIT_Z);
   
    pGroundEntity = mSceneManager->createEntity("GroundEntity", "ground");
    pGroundEntity->setMaterialName("Sandbox/Ground");
    pGroundEntity->setCastShadows(false);
    mSceneManager->getRootSceneNode()->createChildSceneNode()->attachObject(pGroundEntity);

    /*
        Create a light above the world
    */
    pDropLight = mSceneManager->createLight("DropLight");
    pDropLight->setType(Ogre::Light::LT_DIRECTIONAL);
    pDropLight->setDirection(Ogre::Vector3(0.0f, -1.0f, 0.0f)); 
    pDropLight->setDiffuseColour(1.0f, 1.0f, 1.0f);
    mSceneManager->setSkyBox(true, "Sandbox/Skybox" , 50); 
}

//------------------------------------------------------------------------------
// Ogre interface: processing callback, called right before Ogre renders a frame
//------------------------------------------------------------------------------
bool GameEngine::frameStarted(const Ogre::FrameEvent &evt)
{
    updateCameraMovement(evt.timeSinceLastFrame);

    return true;
}


//------------------------------------------------------------------------------
// QWidget interface: inform Qt the minimum allowable size for this widget
//------------------------------------------------------------------------------
QSize GameEngine::minimumSizeHint() const
{
    return QSize(400, 300);
}


//------------------------------------------------------------------------------
// QWidget interface: widget resize callback 
//------------------------------------------------------------------------------
void GameEngine::resizeEvent(QResizeEvent *evt)
{
    if (mWindow)
    {
        mWindow->windowMovedOrResized();
        mCamera->setAspectRatio((float)mViewport->getActualWidth() / (float)mViewport->getActualHeight());
    }
}


//------------------------------------------------------------------------------
// QWidget interface: widget move callback 
//------------------------------------------------------------------------------
void GameEngine::moveEvent(QMoveEvent *evt)
{
    if (mWindow)
    {
        mWindow->windowMovedOrResized();
    }
}


//------------------------------------------------------------------------------
// QWidget interface: widget paint callback
//------------------------------------------------------------------------------
void GameEngine::paintEvent(QPaintEvent *evt)
{
    if (mRoot)
    {
        mRoot->renderOneFrame();
    }
}


//------------------------------------------------------------------------------
// QWidget interface: render tick to keep Ogre redrawing
//------------------------------------------------------------------------------
void GameEngine::timerEvent(QTimerEvent *evt)
{
    if (mRoot)
    {
        mRoot->renderOneFrame();
    }
}


//------------------------------------------------------------------------------
// QWidget interface: key press callback
//------------------------------------------------------------------------------
void GameEngine::keyPressEvent(QKeyEvent *evt)
{
    /*
        Key press event, only one key per event, so switch
    */
    switch (evt->key())
    {
        if (mCameraMode == FirstPersonShooter)
        {
            case Qt::Key_W:     // Move forward
            case Qt::Key_Up:
            {
                mMoveDirection.z = -1;
                break;
            }
            case Qt::Key_S:     // Move backwards
            case Qt::Key_Down:
            {
                mMoveDirection.z = 1;
                break;
            }
            case Qt::Key_A:     // Move left
            case Qt::Key_Left:
            {
                mMoveDirection.x = -1;
                break;
            }
            case Qt::Key_D:     // Move right
            case Qt::Key_Right:
            {
                mMoveDirection.x = 1;
                break;
            }
            case Qt::Key_Q:     // Move down
            case Qt::Key_PageDown:
            {
                mMoveDirection.y = -1;
                break;
            }
            case Qt::Key_E:     // Move up
            case Qt::Key_PageUp:
            {
                mMoveDirection.y = 1;
                break;
            }
        }
        else if (mCameraMode == MouseBased)
        {
            case Qt::Key_Alt:   // Enable lookat point changing
            {
                mMoveCamera = true;
                break;
            }
        
            case Qt::Key_Z:     // Enable zooming to or from lookat point
            {
                mZoomCamera = true;
                break;
            }
        }
    }
}


//------------------------------------------------------------------------------
// QWidget interface: key release callback
//------------------------------------------------------------------------------
void GameEngine::keyReleaseEvent(QKeyEvent *evt)
{
    /*
        Key release event, only one key per event, so switch
    */
    switch (evt->key())
    {
        case Qt::Key_W:         // Stop moving forward
        case Qt::Key_Up:
        case Qt::Key_S:         // Stop moving backwards
        case Qt::Key_Down:
        {
            mMoveDirection.z = 0;
            break;
        }
        case Qt::Key_A:         // Stop moving left
        case Qt::Key_Left:
        case Qt::Key_D:         // Stop moving right
        case Qt::Key_Right:
        {
            mMoveDirection.x = 0;
            break;
        }
        case Qt::Key_Q:         // Stop moving down
        case Qt::Key_PageDown:
        case Qt::Key_E:         // Stop moving up
        case Qt::Key_PageUp:
        {
            mMoveDirection.y = 0;
            break;
        }
        case Qt::Key_Space:     // Create a sound emitter at cursor
        {
            createSoundEmitterAtCursor();
            break;
        }
        case Qt::Key_Delete:    // Delete selected sound emitter
        {
            slotDeleteSelectedSoundEmitter();
            break;
        }
        case Qt::Key_Alt:       // Disable lookat point changing
        {
            mMoveCamera = false;
            break;
        }
        case Qt::Key_Z:         // Disable zooming to or from lookat point
        {
            mZoomCamera = false;
            break;
        }
    }
}


//------------------------------------------------------------------------------
// QWidget interface: mouse press callback
//------------------------------------------------------------------------------
void GameEngine::mousePressEvent(QMouseEvent *evt)
{   
    /*
        Mouse press event, only one button per event, so switch
    */
    switch (evt->button())
    {
        case Qt::LeftButton:
        {
            if (!mMouseDrag && !mManipulator->active())
            {
                if (mMoveCamera)
                {
                    mCameraLookAtPoint = getWorldIntersectionAtCursor();
                }
                else
                {
                    SoundEmitter *soundEmitter = getSoundEmitterAtCursor();

                    SoundManager::getSingleton()->setSelectedSoundEmitter(soundEmitter);
                    
                    if (soundEmitter)
                    {
                        bool isDirectional;
                        soundEmitter->getIsDirectional(&isDirectional);

                        if (!isDirectional && mManipulator->getMode() == Manipulator::Mode_Rotation)
                        {
                            actionMove->trigger();
                        }
                    }
                }
            }
            
            mMouseDrag = true;
            break;
        }
        case Qt::RightButton: // Enable mouse look
        {
            mMouseLook = true;
            mMouseLookClickPoint = evt->pos();

            break;
        }
    }
}


//------------------------------------------------------------------------------
// QWidget interface: mouse release callback
//------------------------------------------------------------------------------
void GameEngine::mouseReleaseEvent(QMouseEvent *evt)
{    
    /*
        Mouse release event, only one button per event, so switch
    */
    switch (evt->button())
    {
        case Qt::LeftButton: // Disable mouse look
        {
            if (mMouseDrag)
            {
                emit changedEmitterPositionOrOrientation();
                mMouseDrag = false;
            }
            break;
        }
        case Qt::RightButton: // Disable mouse look
        {
            mMouseLook = false;
            break;
        }
    }
}

//------------------------------------------------------------------------------
// QWidget interface: mouse move callback
//------------------------------------------------------------------------------
void GameEngine::mouseMoveEvent(QMouseEvent *evt)
{   
    if (mMouseLook)
    {
        if (mCameraMode == FirstPersonShooter)
        {
            // Move the camera if mouse look is enabled
            mCameraNode->yaw(  Ogre::Degree(-mRotateSpeed * (evt->x() - mMouseLookClickPoint.x())), Ogre::Node::TS_WORLD);
            mCameraNode->pitch(Ogre::Degree(-mRotateSpeed * (evt->y() - mMouseLookClickPoint.y())), Ogre::Node::TS_LOCAL);
        }
        else
        {
            mCameraYaw   -= mRotateSpeed * (evt->x() - mMouseLookClickPoint.x()) / 15;
            mCameraPitch += mRotateSpeed * (evt->y() - mMouseLookClickPoint.y()) / 30;
            //updateCameraMovement(0);
        }
    }
    else if(mZoomCamera)
    {
        // Update camera distance from look at point
        mCameraRadius += (evt->y() - mMouseLookClickPoint.y()) / 5.0f;
    }
    else
    {
        static QPoint oldMousePos(0, 0);
        static bool firstFrame = true;

        if (mMouseDrag)
        {
            if (!firstFrame) // Check if this is the first frame of mouse drag, if so just record mouse coords
            {
                if (mManipulator->active())
                {
                    float mouseRelX = evt->pos().x() - oldMousePos.x();
                    float mouseRelY = evt->pos().y() - oldMousePos.y();

                    if (mouseRelX != 0 || mouseRelY != 0)
                    {
                        float mouseX, mouseY;
                        QPoint mousePos = this->mapFromGlobal(QCursor::pos());
                        mouseX = mousePos.x() / (float)this->width();
                        mouseY = mousePos.y() / (float)this->height();
                        Ogre::Ray mouseRay;
                        mouseRay = mCamera->getCameraToViewportRay(mouseX, mouseY);
                        mManipulator->manipulateSelectedSoundEmitter(&mouseRay, mouseRelX, mouseRelY, mCameraNode->getPosition(), mCameraNode->getOrientation().yAxis());
                        dirty();
                    }
                }
            }
            firstFrame = false;
            oldMousePos = evt->pos();
        }
        else
        {
            firstFrame = true; 
        }     
    }

    mMouseLookClickPoint = evt->pos();
}

void GameEngine::wheelEvent(QWheelEvent *evt)
{
    if (mCameraMode == MouseBased)
    {
        mCameraRadius -= evt->delta() * 0.5f;
    }
}

//------------------------------------------------------------------------------
//  Update the position of the camera
//------------------------------------------------------------------------------
void GameEngine::updateCameraMovement(float elapsedTime)
{
    if (mCameraMode == MouseBased)
    {
        Ogre::Vector3 difference, newPosition;
        static float oldPitch = mCameraPitch;

        if (mCameraRadius < 10.0f)
        {
            mCameraRadius= 10.0f;
        }
        
        difference.y = mCameraRadius *        1        * sin(mCameraPitch);

        if ((mCameraLookAtPoint.y + difference.y) < 0)
        {
#if 1
            //difference.y = 0;
#else
            mCameraPitch = oldPitch;
            difference.y = mCameraRadius *        1        * sin(mCameraPitch);
#endif
        }
        oldPitch = mCameraPitch;

        difference.x = mCameraRadius * sin(mCameraYaw) * cos(mCameraPitch);
        difference.z = mCameraRadius * cos(mCameraYaw) * cos(mCameraPitch);
        newPosition = mCameraLookAtPoint + difference;
        
        mCameraNode->setPosition(newPosition);    
        mCameraNode->lookAt(mCameraLookAtPoint, Ogre::Node::TS_WORLD);
    }
    else if (mCameraMode == FirstPersonShooter)
    {
        Ogre::Vector3 moveVector;
        Ogre::Vector3 cameraPosition;

        moveVector = mMoveDirection;
        moveVector.normalise();
        moveVector *= mMoveSpeed;
        moveVector *= elapsedTime;
        
        mCameraNode->translate(moveVector, Ogre::Node::TS_LOCAL);
        
        /*
            Basic collision detection with ground
        */
        cameraPosition = mCameraNode->getPosition();
        
        if (mMovementMode == MovementMode_Walk || (mMovementMode == MovementMode_Fly && cameraPosition.y < (GROUND_HEIGHT + CAMERA_HEIGHT)))
        {
            cameraPosition.y = GROUND_HEIGHT + CAMERA_HEIGHT;
            mCameraNode->setPosition(cameraPosition);
        }
    }

    Ogre::Vector3  ogrePosition  = mCamera->getDerivedPosition();
    Ogre::Vector3  ogreForward   = mCamera->getDerivedDirection();
    Ogre::Vector3  ogreUp        = mCamera->getDerivedUp();

    SoundManager::getSingleton()->update(elapsedTime, ogrePosition, ogreForward, ogreUp);   
    mManipulator->update(mCameraNode->getPosition());

    // If there is a selected sound emitter see if the cursor is hover over it's manipulators, if so activate that manipulator
    if ((SoundManager::getSingleton()->getSelectedSoundEmitter()) && (mMouseDrag == false) && (mMouseLook == false))
    {
        float mouseX, mouseY;
        QPoint mousePos = this->mapFromGlobal(QCursor::pos());
        mouseX = mousePos.x() / (float)this->width();
        mouseY = mousePos.y() / (float)this->height();
        Ogre::Ray mouseRay;
        mouseRay = mCamera->getCameraToViewportRay(mouseX, mouseY);
        mManipulator->mouseHoverManipulator(&mouseRay);
    }
}

void GameEngine::slotSetMovementWalk()
{
    mMovementMode = MovementMode_Walk;
}

void GameEngine::slotSetMovementFly()
{
    mMovementMode = MovementMode_Fly;
}

void GameEngine::slotSetMovementGhost()
{
    mMovementMode = MovementMode_Ghost;
}

void GameEngine::slotSetManipulationMove()
{
    mManipulator->setMode(Manipulator::Mode_Translation);
}

void GameEngine::slotSetManipulationRotate()
{
    mManipulator->setMode(Manipulator::Mode_Rotation);
}

void GameEngine::slotLookAtSelectedSoundEmitter()
{
    bool is2D, isHeadRelative;
    SoundEmitter *selectedSoundEmitter = SoundManager::getSingleton()->getSelectedSoundEmitter();

    selectedSoundEmitter->getIs2D(&is2D);
    selectedSoundEmitter->getIsHeadRelative(&isHeadRelative);
    if (!is2D && !isHeadRelative)
    {
        // Look at the SoundEmitter
        Ogre::Vector3 emitterPosition;

        selectedSoundEmitter->getPosition(&emitterPosition);
        // camera cannot 'lookat' object directly above or below it.
        if (mCameraNode->getPosition().x != emitterPosition.x || mCameraNode->getPosition().z != emitterPosition.z)
        {
            if (mCameraMode == FirstPersonShooter)
            {
                mCameraNode->lookAt(emitterPosition, Ogre::Node::TS_WORLD);
            }
            else if (mCameraMode == MouseBased)
            {
                Ogre::Vector3 cameraPosition = mCameraNode->getPosition();
                mCameraLookAtPoint = emitterPosition;
                mCameraRadius      = emitterPosition.distance(cameraPosition);
            }
        }
    }
}

void GameEngine::slotDeleteSelectedSoundEmitter()
{
    SoundManager::getSingleton()->deleteSoundEmitter(SoundManager::getSingleton()->getSelectedSoundEmitter());
    dirty();
}

Ogre::Vector3 GameEngine::getWorldIntersectionAtCursor()
{
    QPoint         mousePosition     = this->mapFromGlobal(QCursor::pos());
    float          mouseXPercentage  = mousePosition.x() / (float)this->width();
    float          mouseYPercentage  = mousePosition.y() / (float)this->height();        
    Ogre::Ray      mouseRay          = mCamera->getCameraToViewportRay(mouseXPercentage, mouseYPercentage);
    Ogre::Vector3  intersection      = Ogre::Vector3::ZERO;
    
    /*
        Query for hit objects
    */  
    mRaySceneQuery->setRay(mouseRay);
    mRaySceneQuery->setSortByDistance(true);    // First hit item is the closest
    Ogre::RaySceneQueryResult &result = mRaySceneQuery->execute();

    /*
        Check if we actually hit something, and if we are interested in it
    */
    for (Ogre::RaySceneQueryResult::iterator itr = result.begin(); itr != result.end(); itr++)
    {
        if (itr->movable && itr->movable->getName() == "GroundEntity")
        {           
            intersection = mouseRay.getPoint(itr->distance);
            break;
        }
    }
    
    return intersection;
}

SoundEmitter* GameEngine::createSoundEmitterAtCursor()
{
    Ogre::Vector3   position         = getWorldIntersectionAtCursor();
    SoundEmitter   *newSoundEmitter  = NULL;

    if (position != Ogre::Vector3::ZERO)
    {
        QString selectedEventPath = SoundManager::getSingleton()->getSelectedEventPath();
            
        if (!selectedEventPath.isEmpty())
        {
            newSoundEmitter = SoundManager::getSingleton()->createSoundEmitter(selectedEventPath);
        }
        
        if (newSoundEmitter)
        {
            newSoundEmitter->setPosition(&position);
        }
    }

    return newSoundEmitter;
}

SoundEmitter* GameEngine::getSoundEmitterAtCursor()
{
    QPoint         mousePosition     = this->mapFromGlobal(QCursor::pos());
    float          mouseXPercentage  = mousePosition.x() / (float)this->width();
    float          mouseYPercentage  = mousePosition.y() / (float)this->height();        
    Ogre::Ray      mouseRay          = mCamera->getCameraToViewportRay(mouseXPercentage, mouseYPercentage);
    SoundEmitter  *emitter           = NULL;

    /*
        Query for hit objects
    */  
    mRaySceneQuery->setRay(mouseRay);
    mRaySceneQuery->setSortByDistance(true);    // First hit item is the closest
    Ogre::RaySceneQueryResult &result = mRaySceneQuery->execute();

    /*
        Check if we actually hit something, and if we are interested in it
    */
    for (Ogre::RaySceneQueryResult::iterator itr = result.begin(); itr != result.end(); itr++)
    {
        if (itr->movable && !itr->movable->getUserAny().isEmpty())
        {
            emitter = (SoundEmitter*)(Ogre::any_cast<void*>(itr->movable->getUserAny()));
            break;
        }
    }
    
    return emitter;
}

void GameEngine::dragEnterEvent(QDragEnterEvent *evt)
{
    if (evt->mimeData()->hasFormat("Sandbox/EventPath")) 
    {
        evt->acceptProposedAction();
    } 
    else 
    {
        evt->ignore();
    }
}

void GameEngine::dropEvent(QDropEvent *evt)
{
    // Create Sound Emitter
    QStringList eventPathList = ((QString)evt->encodedData("Sandbox/EventPath")).split('|');
    foreach(QString eventPath, eventPathList)
    {
        SoundManager::getSingleton()->createSoundEmitter(eventPath);
        dirty();
    }   
}


void GameEngine::contextMenuEvent(QContextMenuEvent *evt)
{
    SoundEmitter  *cursorEmitter    = getSoundEmitterAtCursor();
    SoundEmitter  *selectedEmitter  = SoundManager::getSingleton()->getSelectedSoundEmitter();

    // Is the cursor on the selected sound node
    if (cursorEmitter != NULL && cursorEmitter == selectedEmitter)
    {
        bool is2D, isDirectional;

        QMenu menu(this);

        mMouseLook = false;
        
        cursorEmitter->getIs2D(&is2D);
        if (!is2D)
        {
            menu.addAction(actionLookAtSelectedSoundEmitter);
            menu.addAction(actionMove);
        }

        cursorEmitter->getIsDirectional(&isDirectional);
        if (isDirectional)
        {
            menu.addAction(actionRotate);
        }
        menu.addSeparator();
        menu.addAction(actionDeleteSelectedSoundEmitter);

        menu.exec(QCursor::pos());
    }
    else
    {
        evt->ignore();
    }
}

void GameEngine::dirty()
{
    /*
        Set the dirty flag.
    */
    static QSettings settings("FMOD", "FMOD Sandbox");
    settings.setValue("dirty", 1);
}

void GameEngine::focusOutEvent(QFocusEvent *evt)
{
    mMoveDirection = Ogre::Vector3::ZERO;
#if 0 
    ((QFrame *)this->parent())->setStyleSheet("QFrame {"
		    "border: 2px solid black;"
		    "border-radius: 2px; }");
#else
    //mOverlayFader->show();
#endif
}

void GameEngine::focusInEvent(QFocusEvent *evt)
{
    mMoveDirection = Ogre::Vector3::ZERO;
#if 0
    ((QFrame *)this->parent())->setStyleSheet("QFrame {"
		    "border: 2px solid white;"
		    "border-radius: 2px; }");
#else
    //mOverlayFader->hide();
#endif
}
