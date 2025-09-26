#include "sound_mesh.h"

int SoundMesh::gEntityCount = 0;

SoundMesh::SoundMesh()
{
    mOgreSceneManager        = Ogre::Root::getSingletonPtr()->getSceneManager("Default SceneManager");
    mOgreEntity              = NULL;
    mOgreSceneNode           = NULL;
    mOgreSceneNodeMinSphere  = NULL;
    mOgreSceneNodePathLine   = NULL;
    mOgreSceneNodeSoundCones = NULL;
}

bool SoundMesh::init(float minDistance, bool isDirectional, void *parent)
{
    char              entityName[32]  = {0};
    Ogre::Entity     *pEntityVector   = NULL;

    Ogre::ManualObject *mInnerCone    = NULL;
    Ogre::ManualObject *mOuterCone    = NULL;

    /*
        Main body
    */
    sprintf(entityName, "%s%d", "SoundNode", gEntityCount++);
    if (isDirectional)
    {
        mOgreEntity = mOgreSceneManager->createEntity(entityName, "speaker.mesh");
    }
    else
    {
        mOgreEntity = mOgreSceneManager->createEntity(entityName, "sphere.mesh"); 
    }
    mOgreEntity->setUserAny(Ogre::Any(parent));
    mOgreEntity->setCastShadows(true);
    
    mOgreSceneNode = mOgreSceneManager->getRootSceneNode()->createChildSceneNode();

    mOgreSceneNodeBody = mOgreSceneNode->createChildSceneNode();
    mOgreSceneNodeBody->attachObject(mOgreEntity);

    /*
        Min distance sphere
    */
    mOgreSceneNodeMinSphere = mOgreSceneNode->createChildSceneNode();
    mOgreSceneNodeMinSphere->setScale(0.01f, 0.01f, 0.01f);
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "Min");
    pEntityVector = mOgreSceneManager->createEntity(entityName, "sphere.mesh");
    pEntityVector->setMaterialName("Sandbox/YellowWire");
    pEntityVector->setCastShadows(false);
    mOgreSceneNodeMinSphere->attachObject(pEntityVector);
    mOgreSceneNodeMinSphere->setScale(minDistance, minDistance, minDistance);

    mOgreSceneNodeSoundCones = mOgreSceneNode->createChildSceneNode();
    
    return true;
}

bool SoundMesh::updateDynamicParts(float minDistance, float innerConeAngle, float outerConeAngle)
{
    char                 entityName[32]  = {0};
    const int            numTris = 50;
    Ogre::Vector3        newPosition; 
    Ogre::Vector3        oldPosition;
    float                innerConeAngleRadians = innerConeAngle * Ogre::Math::PI / 180;
    float                outerConeAngleRadians = outerConeAngle * Ogre::Math::PI / 180;
    Ogre::ManualObject  *mInnerCone = NULL;
    Ogre::ManualObject  *mOuterCone = NULL;

    /*
        Resize minimum distance sphere
    */
    if (minDistance > 0)
    {
        mOgreSceneNodeMinSphere->setScale(minDistance, minDistance, minDistance);
    }

    /*
        Inner Cone
    */
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "InnerCone");
    mOgreSceneManager->destroyManualObject(entityName);

    if (innerConeAngle < 360 && innerConeAngle > 0)
    {
        mInnerCone = mOgreSceneManager->createManualObject(entityName);
        mInnerCone->begin("Sandbox/TransparentLightBlue", Ogre::RenderOperation::OT_TRIANGLE_LIST);
        {
            float angle = 2 * Ogre::Math::PI;
            //float radius = minDistance * 100;
            float radius = 1000;
            Ogre::Vector3 mainPoint(0, 0, 0);
            Ogre::Vector3 oldPoint(radius * sin(angle) * sin(innerConeAngleRadians/2), radius * cos(angle) * sin(innerConeAngleRadians/2), radius * cos(innerConeAngleRadians/2));
            Ogre::Vector3 newPoint;

            for (int count = 0; count < numTris; ++count)
            {
                angle -= 2 * Ogre::Math::PI / numTris;
                newPoint.z = radius * cos(innerConeAngleRadians/2);
                newPoint.x = radius * sin(angle) * sin(innerConeAngleRadians/2);
                newPoint.y = radius * cos(angle) * sin(innerConeAngleRadians/2);
                mInnerCone->position(mainPoint);
                mInnerCone->position(newPoint);
                mInnerCone->position(oldPoint);
                oldPoint = newPoint;
            }
        }
        mInnerCone->end();
        mOgreSceneNodeSoundCones->attachObject(mInnerCone);
    }
    
    /*
        Outer Cone
    */
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "OuterCone");
    mOgreSceneManager->destroyManualObject(entityName);

    if (outerConeAngle < 360 && outerConeAngle > 0 && outerConeAngle != innerConeAngle)
    {
        mOuterCone = mOgreSceneManager->createManualObject(entityName);
        mOuterCone->begin("Sandbox/TransparentDarkBlue", Ogre::RenderOperation::OT_TRIANGLE_LIST);
        {
            float angle = 2 * Ogre::Math::PI;
            //float radius = minDistance * 100;
            float radius = 500;
            Ogre::Vector3 mainPoint(0, 0, 0);
            Ogre::Vector3 oldPoint(radius * sin(angle) * sin(outerConeAngleRadians/2), radius * cos(angle) * sin(outerConeAngleRadians/2), radius * cos(outerConeAngleRadians/2));
            Ogre::Vector3 newPoint;

            for (int count = 0; count < numTris; ++count)
            {
                angle -= 2 * Ogre::Math::PI / numTris;
                newPoint.z = radius * cos(outerConeAngleRadians/2);
                newPoint.x = radius * sin(angle) * sin(outerConeAngleRadians/2);
                newPoint.y = radius * cos(angle) * sin(outerConeAngleRadians/2);
                mOuterCone->position(mainPoint);
                mOuterCone->position(newPoint);
                mOuterCone->position(oldPoint);
                oldPoint = newPoint;
            }
        }
        mOuterCone->end();
        mOgreSceneNodeSoundCones->attachObject(mOuterCone);
    }

    return true;
}

SoundMesh::~SoundMesh()
{

}

bool SoundMesh::setColor(PlayState state)
{
    char materialName[64];
    bool showCones;
    if(!mOgreEntity)
    {
        return false;
    }

    switch(state)
    {
        case STATE_STOPPED:
        {
            strcpy(materialName, "Sandbox/Stopped");
            showCones = false;
            break;
        }

        case STATE_WAITING:
        {
            strcpy(materialName, "Sandbox/Waiting");
            showCones = true;
            break;
        }
        
        case STATE_PLAYING:
        {
            strcpy(materialName, "Sandbox/Playing");
            showCones = true;
            break;
        }
        
        case STATE_PLAYING_NO_CHANNELS:
        {
            strcpy(materialName, "Sandbox/PlayingNoChannels");
            showCones = false; 
            break;
        }
    }

    
    if (mOgreSceneNodeSoundCones)
    {
        // emitters with sound cones use speakermesh whcih has more that one 'SubEnitity'
        mOgreEntity->getSubEntity(0)->setMaterialName(materialName); //PAS
        mOgreSceneNodeSoundCones->setVisible(showCones);
    }
    else
    {
        mOgreEntity->setMaterialName(materialName); //PAS
    }
    return true;
}

bool SoundMesh::getPosition(Ogre::Vector3 *position) const
{
    *position = mOgreSceneNode->getPosition();

    return true;
}


bool SoundMesh::setPosition(const Ogre::Vector3& position)
{
    mOgreSceneNode->setPosition(position);

    return true;
}
bool SoundMesh::getRotationEuler(Ogre::Vector3 *rotation)
{
    *rotation = -mOgreSceneNode->getOrientation().zAxis();

    return true;
}

bool SoundMesh::drawCircle(const Ogre::Vector3& centre, float radius)
{
    /*
        Draw line - circular path
    */    
    Ogre::ManualObject *pPathLine = NULL;
    deletePath();
    
    float const accuracy = 35;
    float theta;
    unsigned point_index = 0;
    char entityName[32] = {0};
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "PathLine");
    pPathLine = mOgreSceneManager->createManualObject(entityName);
    pPathLine->begin("Sandbox/Path", Ogre::RenderOperation::OT_LINE_STRIP);
    
    for(theta = 0; theta <= 2 * Ogre::Math::PI; theta += Ogre::Math::PI / accuracy) 
    {
        pPathLine->position(radius * cos(theta), 0, radius * sin(theta));
        pPathLine->index(point_index++); 
    }
    
    pPathLine->index(0);
    pPathLine->end();
    mOgreSceneNodePathLine = mOgreSceneManager->getRootSceneNode()->createChildSceneNode();
    mOgreSceneNodePathLine->attachObject(pPathLine);
    mOgreSceneNodePathLine->setPosition(centre);

    return true;
}

bool SoundMesh::drawLine(const Ogre::Vector3& startPoint, const Ogre::Vector3& endPoint)
{
    /*
        Draw line - straight path
    */
    Ogre::ManualObject *pPathLine = NULL;
    deletePath();
    
    char entityName[32] = {0};
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "PathLine");
    pPathLine = mOgreSceneManager->createManualObject(entityName);
    pPathLine->begin("Sandbox/Path", Ogre::RenderOperation::OT_LINE_LIST);
    pPathLine->position(Ogre::Vector3::ZERO); 
    pPathLine->position(endPoint - startPoint); 
    pPathLine->end();
    mOgreSceneNodePathLine = mOgreSceneManager->getRootSceneNode()->createChildSceneNode();
    mOgreSceneNodePathLine->attachObject(pPathLine);
    mOgreSceneNodePathLine->setPosition(startPoint);

    return true;
}

bool SoundMesh::deletePath()
{
    char entityName[32] = {0};
    
    sprintf(entityName, "%s%s", mOgreEntity->getName().c_str(), "PathLine");
    mOgreSceneManager->destroyManualObject(entityName);

    mOgreSceneNodePathLine   = NULL;

    return true;
}

bool SoundMesh::rotate(float yawDegrees, float pitchDegrees, float rollDegrees)
{
    mOgreSceneNode->yaw(Ogre::Degree(yawDegrees), Ogre::Node::TS_WORLD);
    mOgreSceneNode->pitch(Ogre::Degree(pitchDegrees), Ogre::Node::TS_LOCAL);
    mOgreSceneNode->roll(Ogre::Degree(rollDegrees), Ogre::Node::TS_LOCAL);

    return true;
}

bool SoundMesh::setRotation(const Ogre::Quaternion& orientation) //OLD
{
    mOgreSceneNode->setOrientation(orientation);

    return true;
}

bool SoundMesh::getRotation(Ogre::Quaternion *orientation) const
{
    *orientation = -mOgreSceneNode->getOrientation();

    return true;
}

bool SoundMesh::showBoundingBox   (bool show)
{
    mOgreSceneNodeBody->showBoundingBox(show);

    return true;
}

bool SoundMesh::setPathPosition(const Ogre::Vector3& position)
{
    if (mOgreSceneNodePathLine)
    {
        mOgreSceneNodePathLine->setPosition(position);
    }

    return true;
}

bool SoundMesh::release()
{
    if (mOgreSceneNodePathLine)
    {
        deletePath();
    }

    if (mOgreSceneNode)
    {
        mOgreSceneManager->destroySceneNode(mOgreSceneNode->getName());
        mOgreSceneManager->destroySceneNode(mOgreSceneNodeMinSphere->getName());
        mOgreEntity              = NULL;
        mOgreSceneNode           = NULL;
        mOgreSceneNodeMinSphere  = NULL;
    }

    delete this;
    return true;
}
