#ifndef GAME_ENGINE_H
#define GAME_ENGINE_H

#include "manipulator.h"
#include "Ogre.h"
#include "sound_emitter.h"
#include <QActionGroup>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QWidget>
#include <QHBoxLayout>
#include <QMenu>

typedef enum MovementMode
{
    MovementMode_Walk,
    MovementMode_Fly,
    MovementMode_Ghost
} MovementMode;

enum CameraMode
{
    FirstPersonShooter,
    MouseBased
};

class GameEngine : public QWidget, public Ogre::FrameListener
{
    Q_OBJECT

  public:

    GameEngine              ();
    ~GameEngine             ();

    // QWidget functions
    QSize  minimumSizeHint  () const;

    // Initialisation functions
    bool   init             ();

  private:
  
    static const int GROUND_HEIGHT = 0;
    static const int CAMERA_HEIGHT = 5;

    // Engine variables
    Ogre::Root           *mRoot;
    Ogre::RenderWindow   *mWindow;

    // Scene variables
    Ogre::SceneManager   *mSceneManager;
    Ogre::Camera         *mCamera;
    Ogre::SceneNode      *mCameraNode;
    Ogre::Viewport       *mViewport;
    Ogre::RaySceneQuery  *mRaySceneQuery;
    Ogre::Overlay        *mOverlayFader;

    // Game variables
    CameraMode            mCameraMode;
    bool                  mMoveCamera;
    bool                  mZoomCamera;
    float                 mCameraRadius;
    float                 mCameraYaw;
    float                 mCameraPitch;
    Ogre::Vector3         mCameraLookAtPoint;

    MovementMode          mMovementMode;
    Ogre::Vector3         mMoveDirection;
    float                 mMoveSpeed;
    float                 mRotateSpeed;

    bool                  mMouseLook; 
    bool                  mMouseDrag;
    QPoint                mMouseLookClickPoint;
    
    Manipulator          *mManipulator;
    QActionGroup        *groupManipulationModes;
    QAction             *actionMove;
    QAction             *actionRotate;
    QAction             *actionLookAtSelectedSoundEmitter;
    QAction             *actionDeleteSelectedSoundEmitter;

   
    // Initialisation functions
    void initRenderSystem                         ();
    void initScene                                ();
    void initWorldContent                         ();

    // Ogre functions
    bool frameStarted                             (const Ogre::FrameEvent &e);

    // QWidget functions
    void resizeEvent                              (QResizeEvent *evt);
    void moveEvent                                (QMoveEvent *evt);
    void paintEvent                               (QPaintEvent *evt);
    void timerEvent                               (QTimerEvent *evt);
    void keyPressEvent                            (QKeyEvent *evt);
    void keyReleaseEvent                          (QKeyEvent *evt);
    void mousePressEvent                          (QMouseEvent *evt);
    void mouseReleaseEvent                        (QMouseEvent *evt);
    void mouseMoveEvent                           (QMouseEvent *evt);
    void wheelEvent                               (QWheelEvent *evt);
    void dragEnterEvent                           (QDragEnterEvent *evt);
    void dropEvent                                (QDropEvent *evt);
    void contextMenuEvent                         (QContextMenuEvent *evt);
    void focusInEvent                             (QFocusEvent *evt);
    void focusOutEvent                            (QFocusEvent *evt);

    // Game functions
    void           updateCameraMovement           (float elapsedTime);
    Ogre::Vector3  getWorldIntersectionAtCursor   ();
    SoundEmitter*  createSoundEmitterAtCursor     ();
    SoundEmitter*  getSoundEmitterAtCursor        ();
    void           dirty                          ();

  public slots:

    void slotLookAtSelectedSoundEmitter();
    void slotDeleteSelectedSoundEmitter();
    void slotSetMovementWalk();
    void slotSetMovementFly();
    void slotSetMovementGhost();
    void slotChangeCameraMode();

  private slots:        
    
    void slotSetManipulationMove();
    void slotSetManipulationRotate();

  signals:

    void createSoundEmitter();
    void changedEmitterPositionOrOrientation();

    
public:
    bool createActions();


};

#endif
