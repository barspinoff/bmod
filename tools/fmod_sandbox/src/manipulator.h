#ifndef MANIPULATOR_H
#define MANIPULATOR_H

#include "Ogre.h"
#include "sound_manager.h"
#include "sound_emitter.h"

#define   YAW_ENABLED  1
#define PITCH_ENABLED  2
#define  ROLL_ENABLED  4
#define   YAW_LOCAL    8
#define PITCH_LOCAL   16
#define  ROLL_LOCAL   32

#define NO_AXIS 0
#define X_AXIS  1
#define Y_AXIS  2
#define Z_AXIS  4

#define mTranslationGlobalNodeSize 4
#define mRotationManipulatorSize    3


#define ARROW_HEAD_LENGTH     1.f
#define ARROW_HEAD_WIDTH      0.4f
#define ARROW_HEAD_NUMTRIS    8

#define ARROW_LINE_WIDTH      0.07f

#define TRANSLATOR_TOLERANCE  0.7f
#define ROTATOR_TOLERANCE     0.7f

#define DRAG_SPEED            0.25f




class TranslatorHandle
{
public:
    TranslatorHandle(Ogre::String name, Ogre::Vector3 direction, const Ogre::String &standardMaterial, Ogre::SceneNode *parent, Ogre::SceneManager *sceneManager);
    //~TranslatorHandle();
    void setHighlighted(bool highlighted);
    void setVisible(bool visible);
    
private:
    Ogre::SceneNode      *mSceneNode;
    Ogre::ManualObject   *mArrowHead;
    Ogre::ManualObject   *mArrowLine;
    Ogre::String          mStandardMaterial;
    Ogre::String          mHighlightMaterial;
};

class TranslationPlane
{
public:
    TranslationPlane(Ogre::String name, Ogre::Vector3 axis1, Ogre::Vector3 axis2, Ogre::SceneNode *parent, Ogre::SceneManager *sceneManager);
    //~TranslationPlane();
    void updatePosition(bool axis1_positive, bool axis2_positive);
    void setVisible(bool visible);

private:
    float             mTranslationPlaneSize;
    Ogre::SceneNode  *mSceneNode;
    Ogre::Vector3     mAxis1;
    Ogre::Vector3     mAxis2;
};

class RotatorHandle
{
public:
    RotatorHandle(Ogre::String name, Ogre::Vector3 axis, const Ogre::String &standardMaterial, Ogre::SceneManager *sceneManager);
    //~RotatorHandle();
    void setParentSceneNode(Ogre::SceneNode *parent);
    void setHighlighted(bool highlighted);

private:
    Ogre::ManualObject   *mCircle;
    Ogre::String          mStandardMaterial;
    Ogre::String          mHighlightMaterial;

};


class Manipulator
{
public:
    typedef enum Mode
    {
        Mode_Translation,
        Mode_Rotation
    } Mode;

    Manipulator(Ogre::SceneManager *sceneManager);

    bool                  mouseHoverManipulator(Ogre::Ray *mouseRay);
    bool                  updateManipulator();
    

    bool                  manipulateSelectedSoundEmitter(Ogre::Ray *mouseRay, int mouseRelX, int mouseRelY, Ogre::Vector3 cameraPosition, Ogre::Vector3 cameraUp);
    bool                  update(Ogre::Vector3 cameraPosition);

    bool active() const           { return (mActive != NO_AXIS); }
    void setMode(const Mode mode) { mMode = mode; }
    Mode getMode() const          { return mMode; }
    
private:
    bool                  connectManipulators();

    float                 mScalingFactor;

    Mode                  mMode;
    unsigned int          mActive;
    unsigned int          mFlags;

    // Translation
    Ogre::SceneNode      *mTranslationGlobalNode;

    bool xPositive, yPositive, zPositive;
    TranslatorHandle *mTransFrontX;
    TranslatorHandle *mTransBackX;
    TranslatorHandle *mTransFrontY;
    TranslatorHandle *mTransBackY;
    TranslatorHandle *mTransFrontZ;
    TranslatorHandle *mTransBackZ;

    Ogre::Plane          mCollisionPlaneXY;
    Ogre::Plane          mCollisionPlaneXZ;
    Ogre::Plane          mCollisionPlaneYZ;

    // Plane Translation
    TranslationPlane     mTranslationPlaneXY;
    TranslationPlane     mTranslationPlaneXZ;
    TranslationPlane     mTranslationPlaneYZ;

    
    // Rotation
    Ogre::SceneNode      *mRotationLocalNode;
    Ogre::SceneNode      *mRotationGlobalNode;

    RotatorHandle *mRotCircleY;
    RotatorHandle *mRotCircleX;

    Ogre::Sphere         *mRotationManipulatorSphere;
};

#endif