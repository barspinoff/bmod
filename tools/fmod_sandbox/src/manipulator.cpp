#include "manipulator.h"


TranslatorHandle::TranslatorHandle(Ogre::String name, Ogre::Vector3 direction, const Ogre::String &standardMaterial, Ogre::SceneNode *parent, Ogre::SceneManager *sceneManager)
{
    /*
        Find an orthonormal basis relative to the direction
    */
    Ogre::Vector3 vec1 = direction.normalisedCopy();
    Ogre::Vector3 vec2 = vec1.perpendicular();
    Ogre::Vector3 vec3 = vec1.crossProduct(vec2);

    Ogre::Vector3 arrowEndPoint = mTranslationGlobalNodeSize * vec1;
    Ogre::Vector3 arrowLineStartPoint = Ogre::Vector3::ZERO;
    Ogre::Vector3 arrowHeadBasePoint = (mTranslationGlobalNodeSize - ARROW_HEAD_LENGTH) * vec1;

    mStandardMaterial = standardMaterial;
    mHighlightMaterial = "Sandbox/SolidYellow";
    mSceneNode = parent->createChildSceneNode();
    
    // Arrow Head
    mArrowHead = sceneManager->createManualObject(name + "_ArrowHead");
    mArrowHead->begin(mStandardMaterial, Ogre::RenderOperation::OT_TRIANGLE_LIST);
    {
        float angle = 0;
        Ogre::Vector3 oldPoint;
        Ogre::Vector3 newPoint;

        for (int count = 0; count < ARROW_HEAD_NUMTRIS + 1; ++count)
        {
            angle += 2 * Ogre::Math::PI / ARROW_HEAD_NUMTRIS;
            newPoint = arrowHeadBasePoint;
            newPoint += (ARROW_HEAD_WIDTH * sin(angle)) * vec2;
            newPoint += (ARROW_HEAD_WIDTH * cos(angle)) * vec3;

            if (count != 0) // Skip the first loop because oldPoint hasn't been set.
            {
                mArrowHead->position(arrowEndPoint);
                mArrowHead->position(newPoint);
                mArrowHead->position(oldPoint);
            }

            oldPoint = newPoint;
        }
    }
    mArrowHead->end();
    mSceneNode->attachObject(mArrowHead);

    // Line
    mArrowLine = sceneManager->createManualObject(name + "_ArrowLine");
    mArrowLine->begin(mStandardMaterial, Ogre::RenderOperation::OT_TRIANGLE_LIST);
    {
        float angle = 0;
        Ogre::Vector3 oldTop;
        Ogre::Vector3 oldBottom;
        Ogre::Vector3 top;
        Ogre::Vector3 bottom;

        for (int count = 0; count < ARROW_HEAD_NUMTRIS + 1; ++count)
        {
            angle += 2 * Ogre::Math::PI / ARROW_HEAD_NUMTRIS;
            top = arrowHeadBasePoint;
            top += (ARROW_LINE_WIDTH * sin(angle)) * vec2;
            top += (ARROW_LINE_WIDTH * cos(angle)) * vec3;
            bottom = arrowLineStartPoint;
            bottom += (ARROW_LINE_WIDTH * sin(angle)) * vec2;
            bottom += (ARROW_LINE_WIDTH * cos(angle)) * vec3;
            
            if (count != 0) // Skip the first loop because oldTop and oldBottom haven't been set.
            {
                mArrowLine->position(top);
                mArrowLine->position(bottom);
                mArrowLine->position(oldBottom);

                mArrowLine->position(oldBottom);
                mArrowLine->position(oldTop);
                mArrowLine->position(top);
            }
            
            oldTop = top;
            oldBottom = bottom;
        }
    }
    mArrowLine->end();
    mSceneNode->attachObject(mArrowLine);
}

void TranslatorHandle::setHighlighted(bool highlighted)
{
    if (highlighted)
    {
        mArrowLine->setMaterialName(0, mHighlightMaterial);
        mArrowHead->setMaterialName(0, mHighlightMaterial);
    }
    else
    {
        mArrowLine->setMaterialName(0, mStandardMaterial);
        mArrowHead->setMaterialName(0, mStandardMaterial);
    }
}

void TranslatorHandle::setVisible(bool visible)
{
    mSceneNode->setVisible(visible, true);
}

TranslationPlane::TranslationPlane(Ogre::String name, Ogre::Vector3 axis1, Ogre::Vector3 axis2, Ogre::SceneNode *parent, Ogre::SceneManager *sceneManager)
{
    Ogre::ManualObject *manualObject = sceneManager->createManualObject(name);
    mAxis1 = axis1;
    mAxis2 = axis2;
    mTranslationPlaneSize = mTranslationGlobalNodeSize * 0.2f; //Note: the real size is double this value because it goes from (-x to x)
    
    mSceneNode = parent->createChildSceneNode();
    

    manualObject->begin("Sandbox/SolidYellow", Ogre::RenderOperation::OT_LINE_STRIP);
    manualObject->position( mAxis1 * mTranslationPlaneSize + mAxis2 * mTranslationPlaneSize);
    manualObject->position(-mAxis1 * mTranslationPlaneSize + mAxis2 * mTranslationPlaneSize);
    manualObject->position(-mAxis1 * mTranslationPlaneSize - mAxis2 * mTranslationPlaneSize);
    manualObject->position( mAxis1 * mTranslationPlaneSize - mAxis2 * mTranslationPlaneSize);
    manualObject->position( mAxis1 * mTranslationPlaneSize + mAxis2 * mTranslationPlaneSize);
    manualObject->end();
    manualObject->setVisible(false);
    
    mSceneNode->attachObject(manualObject);
}

void TranslationPlane::updatePosition(bool axis1_positive, bool axis2_positive)
{
    int flip1 = axis1_positive ? 1 : -1;
    int flip2 = axis2_positive ? 1 : -1;
    
    mSceneNode->setPosition((flip1 * mTranslationPlaneSize) * mAxis1 + (mTranslationPlaneSize * flip2) * mAxis2);
}

void TranslationPlane::setVisible(bool visible)
{
    mSceneNode->setVisible(visible);
}

RotatorHandle::RotatorHandle(Ogre::String name, Ogre::Vector3 axis, const Ogre::String &standardMaterial, Ogre::SceneManager *sceneManager)
{
    /*
        Constant Values
    */
    const unsigned int accuracy  = 32;
    const unsigned int accuracy2 = 8;

    /*
        Find an orthonormal basis relative to the axis
    */
    Ogre::Vector3 vec1 = axis.normalisedCopy();
    Ogre::Vector3 vec2 = vec1.perpendicular();
    Ogre::Vector3 vec3 = vec1.crossProduct(vec2);
    mStandardMaterial = standardMaterial;
    mHighlightMaterial = "Sandbox/SolidYellow";

    mCircle = sceneManager->createManualObject(name + "_Line");

#if 1 //TORUS
    mCircle->begin(mStandardMaterial, Ogre::RenderOperation::OT_TRIANGLE_STRIP);
    unsigned int point_index = 0;
    Ogre::Vector3 centre, oldCentre = mRotationManipulatorSize * vec2;
    float angle = 0;
    float angle2 = 0;
    for(int count = 0; count < accuracy; ++count) 
    {
        float torusWidth = mRotationManipulatorSize * 0.05f;
        angle += 2.0f * Ogre::Math::PI / accuracy;
        centre = (mRotationManipulatorSize * cos(angle)* vec2) + (mRotationManipulatorSize * sin(angle) * vec3);

        for (int count2 = 0; count2 < accuracy2 + 1; ++count2)
        {
            {
                Ogre::Vector3 vec1a(centre.normalisedCopy());
                Ogre::Vector3 vec2a(vec1);

                mCircle->position(centre + torusWidth * sin(angle2) * vec1a + torusWidth * cos(angle2) * vec2a);
                mCircle->index(point_index++); 
            }

            
            {
                Ogre::Vector3 vec1a(oldCentre.normalisedCopy());
                Ogre::Vector3 vec2a(vec1);

                mCircle->position(oldCentre + torusWidth * sin(angle2) * vec1a + torusWidth * cos(angle2) * vec2a);
                mCircle->index(point_index++); 
            }

            angle2 += 2.0f * Ogre::Math::PI / accuracy2;
        }
        oldCentre = centre;
    }
    mCircle->index(0);
    mCircle->end();

#else //RIBBON
    #if 1
        mCircle->begin(mStandardMaterial, Ogre::RenderOperation::OT_TRIANGLE_STRIP);
        unsigned int point_index = 0;
        float angle = 0;
        for(int count = 0; count < accuracy; ++count) 
        {
            float circleWidth = 0.25;
            angle += Ogre::Math::PI / accuracy;
            mCircle->position( (circleWidth / 2) * vec1 + (mRotationManipulatorSize * cos(angle)* vec2) + (mRotationManipulatorSize * sin(angle) * vec3) );
            mCircle->index(point_index++); 
            angle += Ogre::Math::PI / accuracy;
            mCircle->position((-circleWidth / 2) * vec1 + (mRotationManipulatorSize * cos(angle)* vec2) + (mRotationManipulatorSize * sin(angle) * vec3) );
            mCircle->index(point_index++); 
        }
        mCircle->index(0);
        mCircle->end();
    #else //LINE
        mCircle->begin(mStandardMaterial, Ogre::RenderOperation::OT_LINE_STRIP);
        unsigned int point_index = 0;
        for(float angle = 0; angle <= 2 * Ogre::Math::PI; angle += Ogre::Math::PI / accuracy) 
        {
            mCircle->position( (mRotationManipulatorSize * cos(angle)* vec2) + (mRotationManipulatorSize * sin(angle) * vec3) );
            mCircle->index(point_index++); 
        }
        mCircle->index(0);
        mCircle->end();
    #endif
#endif
}

void RotatorHandle::setParentSceneNode(Ogre::SceneNode *parent)
{
    Ogre::SceneNode *oldParent = mCircle->getParentSceneNode();
    if (oldParent)
    {
        oldParent->detachObject(mCircle);
    }

    parent->attachObject(mCircle);
}

void RotatorHandle::setHighlighted(bool highlighted)
{
    if (highlighted)
    {
        mCircle->setMaterialName(0, mHighlightMaterial);
    }
    else
    {
        mCircle->setMaterialName(0, mStandardMaterial);
    }
}

Manipulator::Manipulator(Ogre::SceneManager *sceneManager) : mActive(NO_AXIS), mMode(Mode_Translation), mFlags(YAW_ENABLED|PITCH_ENABLED|PITCH_LOCAL|ROLL_LOCAL), mTranslationGlobalNode(sceneManager->getRootSceneNode()->createChildSceneNode()),
    mTranslationPlaneXY("TransPlaneXY", Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Y, mTranslationGlobalNode, sceneManager),
    mTranslationPlaneXZ("TransPlaneXZ", Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Z, mTranslationGlobalNode, sceneManager),
    mTranslationPlaneYZ("TransPlaneYZ", Ogre::Vector3::UNIT_Y, Ogre::Vector3::UNIT_Z, mTranslationGlobalNode, sceneManager),    
    mCollisionPlaneXY(Ogre::Vector3::UNIT_Z, 0),
    mCollisionPlaneXZ(Ogre::Vector3::UNIT_Y, 0),
    mCollisionPlaneYZ(Ogre::Vector3::UNIT_X, 0)
{    
    /*
        Translation Manipulator Handles
    */
    

    mTransFrontX = new TranslatorHandle("TransFrontX", Ogre::Vector3::UNIT_X, "Sandbox/SolidRed",   mTranslationGlobalNode, sceneManager);
    mTransBackX  = new TranslatorHandle("TransBackX", -Ogre::Vector3::UNIT_X, "Sandbox/SolidRed",   mTranslationGlobalNode, sceneManager);
    mTransFrontY = new TranslatorHandle("TransFrontY", Ogre::Vector3::UNIT_Y, "Sandbox/SolidGreen", mTranslationGlobalNode, sceneManager);
    mTransBackY  = new TranslatorHandle("TransBackY", -Ogre::Vector3::UNIT_Y, "Sandbox/SolidGreen", mTranslationGlobalNode, sceneManager);
    mTransFrontZ = new TranslatorHandle("TransFrontZ", Ogre::Vector3::UNIT_Z, "Sandbox/SolidBlue",  mTranslationGlobalNode, sceneManager);
    mTransBackZ  = new TranslatorHandle("TransBackZ", -Ogre::Vector3::UNIT_Z, "Sandbox/SolidBlue",  mTranslationGlobalNode, sceneManager);

    /*
        Rotation Manipulator Handles
    */
    mRotationLocalNode  = sceneManager->getRootSceneNode()->createChildSceneNode();
    mRotationGlobalNode = sceneManager->getRootSceneNode()->createChildSceneNode();
    
    mRotCircleY = new RotatorHandle("RotCircleY", Ogre::Vector3::UNIT_Y, "Sandbox/SolidRed",   sceneManager);
    mRotCircleX = new RotatorHandle("RotCircleX", Ogre::Vector3::UNIT_X, "Sandbox/SolidGreen", sceneManager);
        
    // Collision sphere
    mRotationManipulatorSphere = new Ogre::Sphere(Ogre::Vector3(0, 0, 0), mRotationManipulatorSize);

    mTranslationGlobalNode->setVisible(false);
    mRotationLocalNode->setVisible(false);
    mRotationGlobalNode->setVisible(false);

    connectManipulators();
}

bool Manipulator::manipulateSelectedSoundEmitter(Ogre::Ray *mouseRay, const int mouseRelX, const int mouseRelY, const  Ogre::Vector3 cameraPosition, const Ogre::Vector3 cameraUp)
{    
    Ogre::Vector3 currentPosition, camRelPos, cameraForward;
    SoundManager::getSingleton()->getSelectedSoundEmitter()->getPathPosition(&currentPosition);
    camRelPos = currentPosition - cameraPosition;  //Direction to emitter from camera
    cameraForward = camRelPos.normalisedCopy();

    switch (mMode)
    {
        case Mode_Translation:
        {
#define NEW_TRANSLATION 1
#if NEW_TRANSLATION        
            Ogre::Plane orientedPlane((camRelPos).normalisedCopy() * -1, currentPosition);

            Ogre::Vector3 newPosition;
            SoundManager::getSingleton()->getSelectedSoundEmitter()->getPathPosition(&newPosition);

            /*
                Create a plane that is aligned to be flat relative to the camera for
                single axis translations
            */
            typedef std::pair<bool, Ogre::Real> CollisionResult;            
            CollisionResult collisionResultOriented = mouseRay->intersects(orientedPlane);
            Ogre::Vector3 col_oriented = mouseRay->getPoint(collisionResultOriented.second);

            if (mActive == X_AXIS)
            {
                newPosition.x = col_oriented.x;
            }
            else if (mActive == Y_AXIS)
            {
                newPosition.y = col_oriented.y;
            }
            else if (mActive == Z_AXIS)
            {
                newPosition.z = col_oriented.z;
            }
            else
            {
                /*
                    Use the existing XY/XZ/YZ planes for duel axis translation
                */
                CollisionResult collisionResultXY = mouseRay->intersects(mCollisionPlaneXY);
                CollisionResult collisionResultXZ = mouseRay->intersects(mCollisionPlaneXZ);
                CollisionResult collisionResultYZ = mouseRay->intersects(mCollisionPlaneYZ);

                if (mActive == (X_AXIS|Y_AXIS) && collisionResultXY.first)
                {                    
                    newPosition = mouseRay->getPoint(collisionResultXY.second);
                }
                else if (mActive == (X_AXIS|Z_AXIS) && collisionResultXZ.first)
                {
                    newPosition = mouseRay->getPoint(collisionResultXZ.second);
                }
                else if (mActive == (Y_AXIS|Z_AXIS) && collisionResultYZ.first)
                {
                    newPosition = mouseRay->getPoint(collisionResultYZ.second);
                }
                else
                {
                    return false; //ray doesn't collide with desired plane
                }
            }

            return SoundManager::getSingleton()->getSelectedSoundEmitter()->setPathPosition(newPosition);
#else
            bool cameraAbove;
            float distanceFromCamera;
            Ogre::Vector3 cameraRight, movementVector, direction, newPosition, displacement;
            Ogre::Vector3 mouseYaxis3d;
            direction = Ogre::Vector3::ZERO;
            displacement = Ogre::Vector3::ZERO;

            /*
                Calculate the direction of the mouse movements relative the difference in
                position b/w the camera and the selected sound emitter.
            */            
            cameraForward.normalise();
            cameraRight = -cameraUp.crossProduct(cameraForward);
            
            /*
                Some funky code that makes manipulator behave in the XZ plane when viewed from above (or below).
            */
            {
                float cameraPitch;

                cameraPitch = fabs(atan( camRelPos.y / sqrt(camRelPos.x * camRelPos.x + camRelPos.z * camRelPos.z) ));
                cameraAbove = (cameraPitch > (Ogre::Math::PI * 0.5f) * 0.5f);
            }

            if ((mActive & Y_AXIS) || cameraAbove) 
            {
                movementVector = cameraUp * (-mouseRelY * DRAG_SPEED) + cameraRight * (mouseRelX * DRAG_SPEED);
            } 
            else
            {
                movementVector = cameraForward * (-mouseRelY * DRAG_SPEED) + cameraRight * (mouseRelX * DRAG_SPEED);
            } 

            distanceFromCamera = currentPosition.distance(cameraPosition);

            /*      
                Find the projection of the mouse movement 3d vector onto the selected axis/axes.
            */
            if (mActive & X_AXIS)
            {
                Ogre::Vector3 movementDirection(Ogre::Vector3::UNIT_X);
                direction += movementDirection.dotProduct(movementVector) * movementDirection;
            }

            if (mActive & Y_AXIS)
            {
                Ogre::Vector3 movementDirection(Ogre::Vector3::UNIT_Y);
                //direction += movementDirection.dotProduct(movementVector) * movementDirection;
                direction += movementDirection.dotProduct(movementVector) * movementDirection * 0.5f;  //PAS
            }

            if (mActive & Z_AXIS)
            {
                Ogre::Vector3 movementDirection(Ogre::Vector3::UNIT_Z);
                direction += movementDirection.dotProduct(movementVector) * movementDirection;
            }
            
            direction.normalise();

            /*
                Additional scaling based on distance from the camera.
            */
            {
                float scale = distanceFromCamera / 100.0f;
                displacement = scale * direction;
            }
           
            newPosition = currentPosition + displacement;
            SoundManager::getSingleton()->getSelectedSoundEmitter()->setPathPosition(newPosition);

            break;
#endif
        }

        case Mode_Rotation:
        {
            switch (mActive)
            {
                case X_AXIS:
                {
                    
                    Ogre::Vector3 pitchIndependantForward = mRotationLocalNode->getOrientation().xAxis().crossProduct(Ogre::Vector3::UNIT_Y);
                    float amount = pitchIndependantForward.dotProduct(cameraForward) < 0 ? mouseRelY : -mouseRelY ;
                    SoundManager::getSingleton()->getSelectedSoundEmitter()->rotate(0, amount, 0);
                    break;
                }

                case Y_AXIS:
                {
                    SoundManager::getSingleton()->getSelectedSoundEmitter()->rotate(mouseRelX, 0, 0);
                    break;
                }
#if 0 // ROLL MANIPULATOR
                case Z_AXIS:
                {
                    SoundManager::getSingleton()->getSelectedSoundEmitter()->rotate(0, 0, mouseRelX);
                    break;
                }
#endif
            }
            break;
        }
    }

    return true;
}

bool Manipulator::update(Ogre::Vector3 cameraPosition)
{
    bool is2D = true;
    SoundEmitter *selectedSoundEmitter;
    
    selectedSoundEmitter = SoundManager::getSingleton()->getSelectedSoundEmitter();
    if (selectedSoundEmitter)
    {
        selectedSoundEmitter->getIs2D(&is2D);
    }

    if (is2D)
    {
        mTranslationGlobalNode->setVisible(false);
        mRotationLocalNode->setVisible(false);
        mRotationGlobalNode->setVisible(false);
        mActive = NO_AXIS;
        return true;
    }
    else
    {
        Ogre::Vector3 emitterPosition;
        Ogre::Quaternion emitterOrientation;

        selectedSoundEmitter->getPosition(&emitterPosition);
        selectedSoundEmitter->getRotation(&emitterOrientation);

        mTranslationGlobalNode->setPosition(emitterPosition);
        mCollisionPlaneXY.d = -emitterPosition.z; 
        mCollisionPlaneXZ.d = -emitterPosition.y; 
        mCollisionPlaneYZ.d = -emitterPosition.x; 
        mRotationLocalNode->setPosition(emitterPosition);
        mRotationLocalNode->setOrientation(emitterOrientation);
        mRotationGlobalNode->setPosition(emitterPosition);
        // Note: global rotation manipulators are always axis aligned.
        mRotationManipulatorSphere->setCenter(emitterPosition);
        
        mScalingFactor = 0.02f * cameraPosition.distance(emitterPosition);
    }
    
    if (mMode == Mode_Translation)
    {
        mRotationLocalNode->setVisible(false);
        mRotationGlobalNode->setVisible(false);
        mTranslationGlobalNode->setScale(mScalingFactor, mScalingFactor, mScalingFactor);
        mTranslationGlobalNode->setVisible(true, false);
        xPositive = ((cameraPosition.x - mTranslationGlobalNode->getPosition().x) > 0);
        yPositive = ((cameraPosition.y - mTranslationGlobalNode->getPosition().y) > 0);
        zPositive = ((cameraPosition.z - mTranslationGlobalNode->getPosition().z) > 0);
        mTransFrontX->setVisible(xPositive);
        mTransBackX->setVisible(!xPositive);
        mTransFrontY->setVisible(yPositive);
        mTransBackY->setVisible(!yPositive);
        mTransFrontZ->setVisible(zPositive);
        mTransBackZ->setVisible(!zPositive);
        mTranslationPlaneXY.updatePosition(xPositive, yPositive);
        mTranslationPlaneXZ.updatePosition(xPositive, zPositive);
        mTranslationPlaneYZ.updatePosition(yPositive, zPositive);
    }
    else if (mMode == Mode_Rotation)
    {
        mTranslationGlobalNode->setVisible(false);
        mRotationLocalNode->setScale(mScalingFactor, mScalingFactor, mScalingFactor);
        mRotationGlobalNode->setScale(mScalingFactor, mScalingFactor, mScalingFactor);
        mRotationManipulatorSphere->setRadius(mScalingFactor * mRotationManipulatorSize);

        mRotationLocalNode->setVisible(true);
        mRotationGlobalNode->setVisible(true);
    }

    return true;
}

bool Manipulator::mouseHoverManipulator(Ogre::Ray *mouseRay)
{
    Ogre::Vector3 emitterPosition;
    Ogre::Vector3 collisionPoint;
    SoundManager::getSingleton()->getSelectedSoundEmitter()->getPosition(&emitterPosition);
        
    switch (mMode)
    {
        case Mode_Translation:
        {
            bool xActive = false, yActive = false, zActive = false;
            bool *planeXY = 0, *planeXZ = 0, *planeYZ = 0;
            float scaledTolerance = TRANSLATOR_TOLERANCE * mScalingFactor;
            float scaledSize = mTranslationGlobalNodeSize * mScalingFactor;

            // Reset the material of all the manipulators
            mTransFrontX->setHighlighted(false);
            mTransBackX->setHighlighted(false);
            mTransFrontY->setHighlighted(false);
            mTransBackY->setHighlighted(false);
            mTransFrontZ->setHighlighted(false);
            mTransBackZ->setHighlighted(false);
            mTranslationPlaneXY.setVisible(false);
            mTranslationPlaneXZ.setVisible(false);
            mTranslationPlaneYZ.setVisible(false);

            typedef std::pair<bool, Ogre::Real> CollisionResult;
            CollisionResult collisionResultXY = mouseRay->intersects(mCollisionPlaneXY);
            CollisionResult collisionResultXZ = mouseRay->intersects(mCollisionPlaneXZ);
            CollisionResult collisionResultYZ = mouseRay->intersects(mCollisionPlaneYZ);

            //XY-Plane
            if (collisionResultXY.first == true)
            {
                collisionPoint = mouseRay->getPoint(collisionResultXY.second);
                float diffX = collisionPoint.x - emitterPosition.x;
                float diffY = collisionPoint.y - emitterPosition.y;
                if (fabs(diffX) < fabs(diffY))
                {
                    if(fabs(diffX) < scaledTolerance && ((diffY > 0 && diffY < scaledSize && yPositive) || (diffY < 0 && diffY > -scaledSize && !yPositive)) )
                    {
                        planeXY = &yActive;
                    }
                }
                else
                {
                    if(fabs(diffY) < scaledTolerance && ((diffX > 0 && diffX < scaledSize && xPositive) || (diffX < 0 && diffX > -scaledSize && !xPositive)) )
                    {
                        planeXY = &xActive;
                    }
                }
            }
                             
            //XZ-Plane 
            if(collisionResultXZ.first == true)
            {                
                collisionPoint = mouseRay->getPoint(collisionResultXZ.second);
                float diffX = collisionPoint.x - emitterPosition.x;
                float diffZ = collisionPoint.z - emitterPosition.z;
                if (fabs(diffX) < fabs(diffZ))
                {
                    if(fabs(diffX) < scaledTolerance && ((diffZ > 0 && diffZ < scaledSize && zPositive) || (diffZ < 0 && diffZ > -scaledSize && !zPositive)) )
                    {
                        planeXZ = &zActive;
                    }
                }
                else
                {
                    if(fabs(diffZ) < scaledTolerance && ((diffX > 0 && diffX < scaledSize && xPositive) || (diffX < 0 && diffX > -scaledSize && !xPositive)) )
                    {
                        planeXZ = &xActive;
                    }
                }
            }

            //YZ-Plane 
            if (collisionResultYZ.first == true)
            {  
                collisionPoint = mouseRay->getPoint(collisionResultYZ.second);
                float diffY = collisionPoint.y - emitterPosition.y;
                float diffZ = collisionPoint.z - emitterPosition.z;
                if (fabs(diffY) < fabs(diffZ))
                {
                    if(fabs(diffY) < scaledTolerance && ((diffZ > 0 && diffZ < scaledSize && zPositive) || (diffZ < 0 && diffZ > -scaledSize && !zPositive)) )
                    {
                        planeYZ = &zActive;
                    }
                }
                else
                {
                    if(fabs(diffZ) < scaledTolerance && ((diffY > 0 && diffY < scaledSize && yPositive) || (diffY < 0 && diffY > -scaledSize && !yPositive)) )
                    {
                        planeYZ = &yActive;
                    }
                }
            }

            // Find plane which is hit first.
            if (collisionResultXY.second < collisionResultYZ.second)              
            {                                               // (a < c)
                if (collisionResultXY.second < collisionResultXZ.second)
                {                                           // (a < c) && (a < b) => a is nearest, 
                    //XY-Plane   
                    if (planeXY)
                    {
                        *planeXY = true;
                    }
                    else // XY-plane wasn't hit
                    {
                        if(collisionResultXZ.second < collisionResultYZ.second)
                        {
                            if (planeXZ)
                            {
                                *planeXZ = true;
                            }
                            else if(planeYZ)
                            {
                                *planeYZ = true;
                            }
                        }
                        else
                        {
                            if (planeYZ)
                            {
                                *planeYZ = true;
                            }
                            else if(planeXZ)
                            {
                                *planeXZ = true;
                            }
                        }
                    }
                }
                else 
                {                                           // (a < c) && (a > b) => b is nearest, a is second nearest
                    //XZ-Plane   
                    if (planeXZ)
                    {
                        *planeXZ = true;
                    }
                    else if (planeXY)
                    {
                        *planeXY = true;
                    }
                    else if (planeYZ)
                    {
                        *planeYZ = true;
                    }
                }
            }
            else
            {                                               // (a > c)
                if (collisionResultXZ.second < collisionResultYZ.second)
                {                                           // (a > c) && (b < c) => b is nearest, c is second nearest
                                        //XZ-Plane   
                    if (planeXZ)
                    {
                        *planeXZ = true;
                    }
                    else if (planeYZ)
                    {
                        *planeYZ = true;
                    }
                    else if (planeXY)
                    {
                        *planeXY = true;
                    }
                }
                else 
                {                                           // (a > c) && (b > c) => c is nearest
                    //YZ-Plane
                    if (planeYZ)
                    {
                        *planeYZ = true;
                    }
                    else // YZ-plane wasn't hit 
                    {  
                        if(collisionResultXY.second < collisionResultXZ.second)
                        {
                            if (planeXY)
                            {
                                *planeXY = true;
                            }
                            else if(planeXZ)
                            {
                                *planeXZ = true;
                            }
                        }
                        else
                        {
                            if (planeXZ)
                            {
                                *planeXZ = true;
                            }
                            else if(planeXY)
                            {
                                *planeXY = true;
                            }
                        }
                    }
                }
            }
                    
            assert(int(xActive) + int(yActive) + int(zActive) <= 1 ); //only one can be active

            if (!xActive && !yActive && !zActive) // Two axis movement (X-Z plane)
            {
                if(collisionResultXZ.first == true)
                {                
                    
                    /*
                        X-Y Plane Highlight
                    */
                    {
                        collisionPoint = mouseRay->getPoint(collisionResultXY.second);
                        float diffX = collisionPoint.x - emitterPosition.x;
                        float diffY = collisionPoint.y - emitterPosition.y;

                        if ( ((diffX > 0 && diffX < scaledSize && xPositive) || (diffX < 0 && diffX > -scaledSize && !xPositive)) && ((diffY > 0 && diffY < scaledSize && yPositive) || (diffY < 0 && diffY > -scaledSize && !yPositive)) )
                        {
                            xActive = true;
                            yActive = true;
                            mTranslationPlaneXY.setVisible(true);
                        }
                    }
                    
                    /*
                        X-Z Plane Highlight
                    */
                    {
                        collisionPoint = mouseRay->getPoint(collisionResultXZ.second);
                        float diffX = collisionPoint.x - emitterPosition.x;
                        float diffZ = collisionPoint.z - emitterPosition.z;

                        if ( ((diffX > 0 && diffX < scaledSize && xPositive) || (diffX < 0 && diffX > -scaledSize && !xPositive)) && ((diffZ > 0 && diffZ < scaledSize && zPositive) || (diffZ < 0 && diffZ > -scaledSize && !zPositive)) )
                        {
                            xActive = true;
                            zActive = true;
                            mTranslationPlaneXZ.setVisible(true);
                        }
                    }

                    /*
                        Y-Z Plane Highlight
                    */
                    {
                        collisionPoint = mouseRay->getPoint(collisionResultYZ.second);
                        float diffY = collisionPoint.y - emitterPosition.y;
                        float diffZ = collisionPoint.z - emitterPosition.z;

                        if ( ((diffY > 0 && diffY < scaledSize && yPositive) || (diffY < 0 && diffY > -scaledSize && !yPositive)) && ((diffZ > 0 && diffZ < scaledSize && zPositive) || (diffZ < 0 && diffZ > -scaledSize && !zPositive)) )
                        {
                            yActive = true;
                            zActive = true;
                            mTranslationPlaneYZ.setVisible(true);
                        }
                    }
                }
            }

            mActive = NO_AXIS;

            if(xActive)
            {
                mActive |= X_AXIS;
                mTransFrontX->setHighlighted(true);
                mTransBackX->setHighlighted(true);
            }
            
            if(yActive)
            {
                mActive |= Y_AXIS;
                mTransFrontY->setHighlighted(true);
                mTransBackY->setHighlighted(true);
            }
            
            if(zActive)
            {
                mActive |= Z_AXIS;
                mTransFrontZ->setHighlighted(true);
                mTransBackZ->setHighlighted(true);           
            }
            
            break;
        } 

        case Mode_Rotation:
        {
            std::pair<bool, Ogre::Real> collisionResult;
            collisionResult = mouseRay->intersects(*mRotationManipulatorSphere);
            mRotCircleY->setHighlighted(false);
            mRotCircleX->setHighlighted(false);

            if (collisionResult.second)
            {
                float absX, absY, absZ;
                Ogre::Vector3 collisionPointRelative, collisionPointLocal;
                Ogre::Quaternion localOrientation;
                collisionPoint = mouseRay->getPoint(collisionResult.second) - emitterPosition;
                localOrientation = mRotationLocalNode->getOrientation();
                Ogre::Quaternion orientationInverse = localOrientation.Inverse();
                collisionPointLocal = localOrientation.Inverse() * collisionPoint;
                float scaledTolerance = ROTATOR_TOLERANCE * mScalingFactor;
                
                absX = (mFlags & PITCH_LOCAL) ? fabs(collisionPointLocal.x) : fabs(collisionPoint.x);
                absY = (mFlags & YAW_LOCAL) ? fabs(collisionPointLocal.y) : fabs(collisionPoint.y);
                absZ = (mFlags & ROLL_LOCAL) ? fabs(collisionPointLocal.z) : fabs(collisionPoint.z);
                if (absX < absZ)
                {
                    if (absX < absY)
                    {
                        if (absX < scaledTolerance && (mFlags & PITCH_ENABLED))
                        {
                            mActive = X_AXIS;
                            mRotCircleX->setHighlighted(true);
                        }
                    }
                    else
                    {
                        if (absY < scaledTolerance && (mFlags & YAW_ENABLED))
                        {
                            mActive = Y_AXIS;
                            mRotCircleY->setHighlighted(true);
                        }
                    }
                }
                else 
                {
                    if (absY < absZ)
                    {
                        if (absY < scaledTolerance && (mFlags & YAW_ENABLED))
                        {
                            mActive = Y_AXIS;
                            mRotCircleY->setHighlighted(true);
                        }
                    }
#if 0 // ROLL MANIPULATOR
                    else
                    {
                        if (absZ < scaledTolerance && (mFlags & ROLL_ENABLED))
                        {
                            mActive = Z_AXIS;
                        }
                    }
#endif
                }
            }
            else
            {
                mActive = NO_AXIS;
            }
            
            break;
        }
    }

    return true;
}

bool Manipulator::connectManipulators()
{
    mRotationLocalNode->detachAllObjects();
    mRotationGlobalNode->detachAllObjects();
    
    if (mFlags & PITCH_ENABLED)
    {
        if (mFlags & PITCH_LOCAL)
        {
            mRotCircleX->setParentSceneNode(mRotationLocalNode);
        }
        else 
        {
            mRotCircleX->setParentSceneNode(mRotationGlobalNode);
        }
    }

    if (mFlags & YAW_ENABLED)
    {
        if (mFlags & YAW_LOCAL)
        {
            mRotCircleY->setParentSceneNode(mRotationLocalNode);
        }
        else 
        {
            mRotCircleY->setParentSceneNode(mRotationGlobalNode);
        }
    }

    return true;
}