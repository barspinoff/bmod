#ifndef FMOD_SOUND_NODE_INCLUDED
#define FMOD_SOUND_NODE_INCLUDED

#include "fmod_event.hpp"
#include "sound_mesh.h"
#include <QString>
#include <QObject>

#define MINHEIGHT 2

typedef enum MovementType 
{
    NO_MOVEMENT,
    PATH_LINE,
    PATH_CIRCLE
};

class SoundEmitter : public QObject
{
    Q_OBJECT

  public:
    
    SoundEmitter              (FMOD::EventSystem *fmodEventSystem, QObject *parent = 0);
    ~SoundEmitter             ();


    /*
        Game Functions
    */
    bool init              (QString eventPath);
    bool getIs2D           (bool *is2D);
    bool getIsHeadRelative (bool *isHeadRel);
    bool getIsDirectional  (bool *isDirectional);
    bool showBoundingBox   (bool show);
    bool updateColor       ();//(bool active);
    bool deletePath        ();
    bool update            (float timeElapsed);
    bool release           ();


    // General Properties
    bool getName           (QString *name);
    bool setName           (QString name);
    bool getFMODEventPath  (QString *eventPath);

    bool isPlaying         (PlayState *isPlaying);
    bool setPlayState      (PlayState isPlaying);
    bool play              (bool flagonly = false);
    bool stop              (bool flagonly = false);
    bool wait              ();
    bool adjustChannelCount(int difference);
    
    bool getPosition       (Ogre::Vector3 *position);
    bool setPosition       (Ogre::Vector3 *position);
    bool getPathPosition   (Ogre::Vector3 *position);
    bool setPathPosition   (Ogre::Vector3 position);

    bool rotate            (float yawDegrees, float pitchDegrees, float rollDegrees);
    bool getRotation       (Ogre::Quaternion *rotation); //OLD (still in use)
    bool setRotation       (Ogre::Quaternion rotation = Ogre::Quaternion::IDENTITY); //OLD
    
    bool getRotation       (Ogre::Vector3 *direction); //NEW
    bool setRotation       (Ogre::Vector3 direction = Ogre::Vector3::ZERO); //NEW

    // Movement Properties
    bool isMoving          (bool *moving);
    bool setIsMoving       (bool moving);
    bool getMoveSpeed      (float *speed);
    bool setMoveSpeed      (float speed);

    bool getMovementMode   (MovementType *mode);

    bool createPath        (const Ogre::Vector3& oldPosition, MovementType mode); //OLD

    bool setPathLine       (const Ogre::Vector3& startPoint, const Ogre::Vector3& endPoint); //NEW
    bool getPathLine       (Ogre::Vector3 *startPoint, Ogre::Vector3 *endPoint); //NEW
    bool setPathCircle     (const Ogre::Vector3& centrePoint, const Ogre::Vector3& startPosition); //NEW
    bool setPathCircle     (const Ogre::Vector3& centrePoint, float radius); //NEW
    bool getPathCircle     (Ogre::Vector3 *centrePoint, float *radius); //NEW
    

    // Parameter Properties
    bool getParameter      (int index, FMOD::EventParameter **param) const;
    bool getNumParams      (int *numParams) const;

    
  private:
    SoundMesh              *mSoundMesh;
    FMOD::EventSystem      *mFMODEventSystem;

    // Properties
    FMOD::Event            *mFMODEvent;
    bool                    mIs2D;
    bool                    mIsHeadRelative;
    bool                    mIsDirectional;
    QString                 mName;
    QString                 mEventPath;
    bool                    mJustFailIfQuietest;

    // Variables
    PlayState               mPlayState;
    int                     mNumChannels;
    float                   mYaw;
    float                   mPitch;

    // Movement
    MovementType            mMoveMode;
    bool                    mMoving;
    float                   mMoveSpeed;
    float                   mProgress;
    float                   mLength;

    // Ciruclar Movement
    Ogre::Vector3           mCentre;
    float                   mRadius;

    // Straight Line Movement
    Ogre::Vector3           mStartPoint;
    Ogre::Vector3           mEndPoint;

    bool initGeometry           ();
    bool validate               ();
    bool updateFMODRotation     (const Ogre::Vector3& orientation);
    bool reInit                 ();
    bool updateLineMovement     (float timeElapsed);
    bool updateCircleMovement   (float timeElapsed);
    bool updateFMODVelocity     (const Ogre::Vector3& movementDirection);

    
signals:
    void isPlayingChangedSignal();
};




#endif