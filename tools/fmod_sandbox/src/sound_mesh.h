#ifndef SOUND_MESH_H
#define SOUND_MESH_H

#include "Ogre.h"

typedef enum PlayState 
{
    STATE_STOPPED,
    STATE_PLAYING,
    STATE_WAITING,
    STATE_PLAYING_NO_CHANNELS
};


class SoundMesh
{

public:
    SoundMesh();
    ~SoundMesh();
    bool init              (float minDistance, bool isDirectional, void *parent);
    bool updateDynamicParts(float minDistance, float innerConeAngle, float outerConeAngle);
    bool setPosition       (const Ogre::Vector3& position);
    bool getPosition       (Ogre::Vector3 *position) const;
    bool setPathPosition   (const Ogre::Vector3& position);
    bool rotate            (float yawDegrees, float pitchDegrees, float rollDegrees);

    bool setRotation       (const Ogre::Quaternion& orientation);

    bool getRotation       (Ogre::Quaternion *orientation) const;
    bool getRotationEuler  (Ogre::Vector3 *rotation);

    bool setColor          (PlayState state);
    bool showBoundingBox   (bool show);
    bool drawCircle        (const Ogre::Vector3& centre, float radius);
    bool drawLine          (const Ogre::Vector3& start, const Ogre::Vector3& end);
    bool deletePath        ();
    bool release           ();

private:
    static int             gEntityCount; 
    void                   *mParent;
    
    Ogre::SceneManager     *mOgreSceneManager;
    Ogre::Entity           *mOgreEntity;
    Ogre::SceneNode        *mOgreSceneNode;
    Ogre::SceneNode        *mOgreSceneNodeBody;
    Ogre::SceneNode        *mOgreSceneNodeMinSphere;
    Ogre::SceneNode        *mOgreSceneNodePathLine;
    Ogre::SceneNode        *mOgreSceneNodeSoundCones;
};
#endif