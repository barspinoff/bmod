#include "sound_emitter.h"
#include "log_manager.h"

static QList<SoundEmitter*> sAllEmitters;

FMOD_RESULT F_CALLBACK eventCallback(  FMOD_EVENT *  event,   FMOD_EVENT_CALLBACKTYPE  type,   void *  param1,   void *  param2,   void *  userdata)
{
    FMOD::Event       *pEvent = (FMOD::Event *)event;
    SoundEmitter      *pSoundEmitter;
    
    pSoundEmitter = (SoundEmitter *)userdata;

    if(!pSoundEmitter || !sAllEmitters.contains(pSoundEmitter))
    {
        return FMOD_ERR_EVENT_INTERNAL;
    }
    
    switch(type)
    {
        case FMOD_EVENT_CALLBACKTYPE_EVENTSTARTED:
        {
            pSoundEmitter->play(true); 
            break;
        }

        case FMOD_EVENT_CALLBACKTYPE_EVENTFINISHED:
        {
            pSoundEmitter->stop(true);
            break;
        }

        case FMOD_EVENT_CALLBACKTYPE_STOLEN:
        {
            pSoundEmitter->wait();
            break;
        }

        case FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_START:
        {
            pSoundEmitter->adjustChannelCount(1);
            break;
        }

        case FMOD_EVENT_CALLBACKTYPE_SOUNDDEF_END:
        {
            pSoundEmitter->adjustChannelCount(-1);
            break;
        }
    }
    
    return FMOD_OK;
}

SoundEmitter::SoundEmitter(FMOD::EventSystem *fmodEventSystem, QObject *parent) : 
    QObject(parent),
    mFMODEventSystem(fmodEventSystem),
    mFMODEvent(NULL),
    mSoundMesh(NULL),
    mIs2D(false),
    mIsHeadRelative(false),
    mIsDirectional(false),
    mName(),
    mEventPath(),
    mJustFailIfQuietest(false),
    mPlayState(STATE_PLAYING),
    mNumChannels(0),
    mYaw(0.f),
    mPitch(0.f),
    mMoveMode(NO_MOVEMENT),
    mMoving(false),
    mMoveSpeed(0),
    mProgress(0),
    mLength(0),
    mCentre(Ogre::Vector3::ZERO),
    mRadius(0),
    mStartPoint(Ogre::Vector3::ZERO),
    mEndPoint(Ogre::Vector3::ZERO)
{
    sAllEmitters.append(this);
}

SoundEmitter::~SoundEmitter()
{
    sAllEmitters.removeAll(this);
}

bool SoundEmitter::init(QString eventPath)
{
    FMOD_RESULT  result                = FMOD_OK;
    FMOD_MODE    mode                  = FMOD_DEFAULT;
    int          maxPlaybackBehaviour  = 0;

    mEventPath = eventPath;
    
    result = mFMODEventSystem->getEvent(mEventPath.toLatin1(), FMOD_EVENT_INFOONLY , &mFMODEvent);
    if (result == FMOD_ERR_EVENT_NOTFOUND)
    {
        LogManager::getSingleton()->logPrint(QString("FEV / FSB file(s) have changed since config was saved. Error loading '%0'").arg(eventPath), Log_Error);
        return false;
    }    
    ERRCHECK_FATAL(result, false);

    // Check if the event is '2D'
    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_MODE, &mode);
    ERRCHECK_FATAL(result, false);
    mIs2D = (mode == FMOD_2D);

    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_3D_POSITION, &mode);
    ERRCHECK_FATAL(result, false);
    mIsHeadRelative = (mode == FMOD_3D_HEADRELATIVE);

    if (mIs2D || mIsHeadRelative)
    {
        mIsDirectional = false;
    }
    else
    {
        mIsDirectional = true;
        mSoundMesh = new SoundMesh();
        if (!initGeometry())
        {
            return false;
        }
        if (!setRotation(Ogre::Quaternion::IDENTITY))
        {
            return false;
        }
    }

    // Check if the event has max playbacks behaviour 'JustFailIfQuietest'
    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_MAX_PLAYBACKS_BEHAVIOR, &maxPlaybackBehaviour);
    ERRCHECK_FATAL(result, false);

    mJustFailIfQuietest = (maxPlaybackBehaviour == 5);

    if (!mJustFailIfQuietest)  // Load properly
    {
        result = mFMODEventSystem->getEvent(mEventPath.toLatin1(), FMOD_EVENT_DEFAULT , &mFMODEvent);
        ERRCHECK_FATAL(result, false);

        // Set callback before starting event
        result = mFMODEvent->setCallback(eventCallback, this);
        ERRCHECK_FATAL(result, false);

        result = mFMODEvent->start();
        ERRCHECK_FATAL(result, false);
    }
    else
    { 
        mPlayState = STATE_WAITING;  // JustFailIfQuietest handled by update()
    }
  
    return true;
}

bool SoundEmitter::reInit()
{
    FMOD_RESULT result = FMOD_OK;

    if (!mJustFailIfQuietest)
    {        
        result = mFMODEventSystem->getEvent(mEventPath.toLatin1(), FMOD_EVENT_DEFAULT , &mFMODEvent); 
        ERRCHECK_FATAL(result, false);
    }

    if (!mIs2D)
    {
        Ogre::Vector3 position;
        mSoundMesh->getPosition(&position);

        // Get orientation
        Ogre::Vector3  orientation;
        if (!mSoundMesh->getRotationEuler(&orientation))
        {
            return false;
        }
        // Set the position/orientation of the event
        result = mFMODEvent->set3DAttributes((FMOD_VECTOR*)&position, 0, (FMOD_VECTOR*)&orientation);
        ERRCHECK_FATAL(result, false);
    }

    // Set the callback
    result = mFMODEvent->setCallback( eventCallback, this );
    ERRCHECK_FATAL(result, false);

    if (!mJustFailIfQuietest) //Start after callback has been added
    {        
        result = mFMODEvent->start();
        ERRCHECK_FATAL(result, false);
    }

    return updateColor();
}

bool SoundEmitter::initGeometry()
{
    Ogre::Vector3 position;
    float         minDistance   = 0.0f;
    float         insideAngle   = 0.0f;
    float         outsideAngle  = 0.0f;
    FMOD_RESULT   result;

    if (mIs2D) //If it's 2D then it doesn't need a soundmesh.
    {
        return true;
    }

    /*
        Get the properties of the event relating to the sound mesh.
    */
    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_3D_MINDISTANCE, &minDistance);
    ERRCHECK_FATAL(result, false);

    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_3D_CONEINSIDEANGLE, &insideAngle);
    ERRCHECK_FATAL(result, false);

    result = mFMODEvent->getPropertyByIndex(FMOD_EVENTPROPERTY_3D_CONEOUTSIDEANGLE, &outsideAngle);
    ERRCHECK_FATAL(result, false);

    if (insideAngle == 360)
    {
        mIsDirectional = false;
    }
   
    mSoundMesh->init(minDistance, mIsDirectional, this);
    
    /*
        Update the position so that the node is placed in front of the camera in case there is no (mousepick) setPosition called after creation.
    */
    {
        Ogre::Vector3 listenerPosition, listenerDirection;
        FMOD_RESULT result = mFMODEventSystem->get3DListenerAttributes(0, (FMOD_VECTOR *)&listenerPosition, NULL, (FMOD_VECTOR *)&listenerDirection, NULL);
        ERRCHECK_FATAL(result, false);        
        float distanceInFrontOfCamera = 25.0f;

        position = listenerPosition + (listenerDirection * distanceInFrontOfCamera);

        // Position randomization
        float randomDistance = 5.0f;
        unsigned int myPrime = 1231;
        position.x += (randomDistance) * ( 0.5 - ( (rand() % myPrime)/( (float)myPrime) ) );
        position.z += (randomDistance) * ( 0.5 - ( (rand() % myPrime)/( (float)myPrime) ) );
    }
    setPosition(&position);

    if (mIsDirectional)
    {
        mSoundMesh->updateDynamicParts(-1, insideAngle, outsideAngle);
    }

    if(!mJustFailIfQuietest)
    {
        //use callback instead?
        if (!updateColor()) 
        {
            return false;
        }
    }

    return true;
}


bool SoundEmitter::update(float timeElapsed)
{
    FMOD_RESULT result;

    /*
        Update Movement
    */
    if (mMoveMode != NO_MOVEMENT && !mIs2D && !mIsHeadRelative)
    {    
        if (mMoving)
        {
            mProgress += (mMoveSpeed / mLength) * timeElapsed; 
        }

        if (mMoveMode == PATH_CIRCLE)
        {
            updateCircleMovement(timeElapsed);
        }
        else if (mMoveMode == PATH_LINE)
        {
            updateLineMovement(timeElapsed);
        }
    }

    /*
        Update 'JustFailIfQuietest' events.
    */
    if (mJustFailIfQuietest)
    {
        // Check if it *should* be waiting.
        if (mPlayState == STATE_PLAYING)
        {
            mPlayState = validate() ? STATE_PLAYING : STATE_WAITING;
        }

        if (mPlayState == STATE_WAITING)
        {
            // Test whether the event should fail using INFOONLY flag
            result = mFMODEventSystem->getEvent(mEventPath.toLatin1(), FMOD_EVENT_INFOONLY , &mFMODEvent);
            ERRCHECK_FATAL(result, false);

            // Set Event properties
            if (!reInit())
            {
                return false;
            }

            // Attempt to get a real instance of the event
            result = mFMODEventSystem->getEvent(mEventPath.toLatin1(), FMOD_EVENT_DEFAULT , &mFMODEvent); 
            if (result == FMOD_OK) // Success
            {
                mPlayState = STATE_PLAYING;

                result = mFMODEvent->start();
                ERRCHECK_FATAL(result, false);
                
                //use callback instead?
                if (!updateColor())
                {
                    return false;
                }
            }
            else if(result == FMOD_ERR_EVENT_FAILED) //failed (too quiet)
            {
                //use callback instead?
                updateColor();
            }
            else
            {
                LogManager::getSingleton()->logFMODError(result);
                return false;
            }
        }
    }

    return true;
}

bool SoundEmitter::updateCircleMovement(float timeElapsed)
{
    Ogre::Vector3 newPosition;
    Ogre::Vector3 movementDirection = Ogre::Vector3::ZERO;
    Ogre::Vector3 displacement;

    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    if (mProgress != mProgress) //check for #INF
    {
        return false;
    }

    while (mProgress > 2 * Ogre::Math::PI) { mProgress -= 2 * Ogre::Math::PI; } // 0 < mProgress < (2*Ogre::Math::PI)

    displacement.x = mRadius * cos(mProgress);
    displacement.y = 0.0f;
    displacement.z = mRadius * sin(mProgress);
    newPosition = mCentre + displacement;

    // Direction Ogre::Math::PI/2 out of phase with displacement
    movementDirection.x = -sin(mProgress); 
    movementDirection.y = 0.0f;
    movementDirection.z = cos(mProgress);

    if (!setPosition(&newPosition))
    {
        return false;
    }

    return updateFMODVelocity(movementDirection);
}

bool SoundEmitter::updateLineMovement(float timeElapsed)
{
    Ogre::Vector3 newPosition;
    Ogre::Vector3 movementDirection = Ogre::Vector3::ZERO;

    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    if(mProgress != mProgress) //#INF or #NAN
    {
        //deletePath();
        return false;
    }

    while (mProgress > 2.0f)  // 0 < mProgress < 2
    {
        mProgress -= 2.0f;
    }  
    
    if(mProgress < 1)   // (0 to 1) = start to end
    {
        newPosition = mStartPoint * (1 - mProgress) + mEndPoint * mProgress;
        movementDirection = mEndPoint - mStartPoint;
        movementDirection.normalise();
    }
    else                // (1 to 2) = end to start
    {
        float tempProgress = mProgress - 1;
        newPosition = mStartPoint * (tempProgress) + mEndPoint * (1 - tempProgress);
        movementDirection = mStartPoint - mEndPoint;
        movementDirection.normalise();
    }

    if (!setPosition(&newPosition))
    {
        return false;
    }

    return updateFMODVelocity(movementDirection);
}


bool SoundEmitter::updateFMODVelocity(const Ogre::Vector3& movementDirection)
{
    FMOD_RESULT result;

    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }
    
    // Invalid handle error
    result = (((result = mFMODEvent->set3DAttributes(0, (FMOD_VECTOR*)&(movementDirection*mMoveSpeed))) == FMOD_ERR_INVALID_HANDLE) ? FMOD_OK : result );
    ERRCHECK_FATAL(result, false);

    return true;
}


bool SoundEmitter::isPlaying(PlayState *isPlaying)
{
    *isPlaying = mPlayState;
    return true;
}


bool SoundEmitter::play(bool flagonly)
{
    if (mJustFailIfQuietest)  // JustFailIfQuietest handled by update()
    {
        mPlayState = STATE_WAITING;
        return true;
    }

    mPlayState = STATE_PLAYING;

    if (flagonly)
    {
        adjustChannelCount(0);
        return updateColor();
    }

    if (!validate())
    {
        // Get a new handle
        return reInit();
    }
    else
    {
        FMOD_RESULT result = mFMODEvent->start();
        return updateColor();
    }

    return true;
}

bool SoundEmitter::stop(bool flagonly)
{
    FMOD_RESULT result;
    // Note: event stolen call back will always be followed by event finished.
    //   if (mPlayState == STATE_WAITING) then this is the case and we don't want to 
    //   change it to STATE_STOPPED, so do nothing.
    if (flagonly) 
    {
        if (mPlayState != STATE_WAITING)
        {
            mPlayState = STATE_STOPPED;
        }

        return updateColor();
    }

    mNumChannels = 0;
    mPlayState = STATE_STOPPED;
    result = mFMODEvent->stop();

    if (result != FMOD_OK && !((mJustFailIfQuietest) && ((result == FMOD_ERR_INVALID_HANDLE) || (result == FMOD_ERR_EVENT_INFOONLY)) ) )
    {
        LogManager::getSingleton()->logFMODError(result);
        return false;
    }

    return updateColor();
}

bool SoundEmitter::wait()
{
    if (mJustFailIfQuietest)
    {
        mPlayState = STATE_WAITING;
    }
    else
    {
        mPlayState = STATE_STOPPED;  
    }

    return updateColor();
}

bool SoundEmitter::adjustChannelCount(int value)
{
    mNumChannels += value;
    if (mNumChannels < 0) mNumChannels = 0;
    
    if (mPlayState == STATE_PLAYING && mNumChannels == 0)
    {
        mPlayState = STATE_PLAYING_NO_CHANNELS;
    }

    if (mPlayState == STATE_PLAYING_NO_CHANNELS && mNumChannels > 0)
    {
        play(true);
    }
    
    return updateColor();
}

bool SoundEmitter::updateColor()
{
    emit isPlayingChangedSignal();

    if ((!mIs2D || !mIsHeadRelative) && (mSoundMesh != NULL))
    {
        return mSoundMesh->setColor(mPlayState);
    }

    return true;
}


bool SoundEmitter::createPath(const Ogre::Vector3& oldPosition, MovementType mode)
{
    /*
        The distance b/w the centre and the new position is the radius
        The angle b/w this line and the x axis is the initial 'angle' value
    */
    Ogre::Vector3 newPosition;

    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    mSoundMesh->getPosition(&newPosition);

    if (oldPosition == newPosition) // Zero length movement path
    {
        return true;
    }

    if (mMoveMode != NO_MOVEMENT)
    {
        deletePath();
    }

    mMoving = true;
    mMoveMode = mode;

    if(mMoveMode == PATH_CIRCLE)
    {
        float difference;

        mCentre = oldPosition;
        mRadius = newPosition.distance(oldPosition);
        mLength = mRadius * 2 * Ogre::Math::PI;

        difference = (newPosition.x - oldPosition.x) / mRadius;
        mProgress = acos(difference);

        if ((newPosition.z - oldPosition.z) < 0) // Compensate for arccos not covering the entire circle
        {
            mProgress *= -1;
        }

        mSoundMesh->drawCircle(mCentre, mRadius);
    }
    else if (mMoveMode == PATH_LINE)
    {
        mStartPoint = newPosition;
        mEndPoint = oldPosition;
        mLength = 2 * mEndPoint.distance(mStartPoint);
        mProgress = 0;
        mSoundMesh->drawLine(mStartPoint, mEndPoint);
    }

    return true;
}


bool SoundEmitter::deletePath()
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    mMoveMode                = NO_MOVEMENT;
    mMoving                  = false; 
    mRadius                  = 0;
    mMoveSpeed               = 0;
    mProgress                = 0;
    mLength                  = 0;
    mCentre                  = Ogre::Vector3::ZERO;
    mStartPoint              = Ogre::Vector3::ZERO;
    mEndPoint                = Ogre::Vector3::ZERO;
    mSoundMesh->deletePath();

    return true;
}

bool SoundEmitter::getIs2D(bool *is2D)
{
    *is2D = mIs2D;
    return true;
}

bool SoundEmitter::getIsHeadRelative(bool *isHeadRel)
{
    *isHeadRel = mIsHeadRelative;
    return true;
}

bool SoundEmitter::getIsDirectional(bool *isDirectional)
{
    *isDirectional = mIsDirectional;
    return true;
}

bool SoundEmitter::setIsMoving(bool moving)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    mMoving =  moving;
    return true;
}

bool SoundEmitter::isMoving(bool *moving)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    *moving = mMoving;
    return true;
}

bool SoundEmitter::setMoveSpeed(float speed)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    mMoveSpeed = speed;
    return true;
}

bool SoundEmitter::getMoveSpeed(float *speed)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    *speed = mMoveSpeed;
    return true;
}

bool SoundEmitter::getMovementMode(MovementType *mode)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    *mode = mMoveMode;
    return true;
}

bool SoundEmitter::validate()
{
    bool tempMute;
    FMOD_RESULT result;

    result = mFMODEvent->getMute(&tempMute);

    return (result != FMOD_ERR_INVALID_HANDLE);
}

bool SoundEmitter::release()
{
    if (mFMODEvent)
    {
        mFMODEvent->setCallback(0,0);
        mFMODEvent->stop();
        mFMODEvent = NULL;
    }

    if (mSoundMesh)
    {
        mSoundMesh->release();
    }

    delete this;
    return true;
}

bool SoundEmitter::getPosition(Ogre::Vector3 *position)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    bool result;
    result = mSoundMesh->getPosition(position); 
    return result;
}

bool SoundEmitter::getPathPosition(Ogre::Vector3 *position)
{
    if (mMoveMode == NO_MOVEMENT)
    {
        getPosition(position);
    }
    else if(mMoveMode == PATH_CIRCLE)
    {
        *position = mCentre;
    }
    else if (mMoveMode == PATH_LINE)
    {
        *position = mStartPoint;
    }

    return true; 
}

/* Sets the position of the SoundEmitter
                This vector is in head relative coordinates! This will set the
                position of the emitter itself. This should not be used if the
                emitter has a movement path defined.
        */
bool SoundEmitter::setPosition(Ogre::Vector3 *position)
{
    if (mIs2D)
    {
        return true;
    }

    // Position gets modified so it needs to be passed as pointer.
    position->y  = (position->y < MINHEIGHT) ? MINHEIGHT : position->y;

    /*
        Update FMOD with the new position
    */
    {
        FMOD_RESULT  result;        
        result = mFMODEvent->set3DAttributes((FMOD_VECTOR*)position, NULL); //PAS test this type cast
        if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE) //PAS - Is this constantly returning ERR_INVALID_HANDLE for JFIQ events?
        {
            LogManager::getSingleton()->logFMODError(result); 
            return false;
        }
    }

    if (mIsHeadRelative)
    {
        return true;
    }

    mSoundMesh->setPosition(*position);

    return true;
}
/* Sets the position of the SoundEmitter's path if it has one
                This vector is in head relative coordinates! If this emitter has a
                movement path defined this function will move the entire path. If it
                doesn't have a path this will act like a call to setPosition().
        */
bool SoundEmitter::setPathPosition(Ogre::Vector3 position)
{
    if (mIs2D)
    {
        return true;
    }

    position.y  = (position.y < MINHEIGHT) ? MINHEIGHT : position.y;

    if (mMoveMode == NO_MOVEMENT)
    {
        setPosition(&position);
    }
    if (mIsHeadRelative)
    {
        return false;
    }
    if(mMoveMode == PATH_CIRCLE)
    {
        mCentre = position;
        mSoundMesh->setPathPosition(mCentre);
    }
    else if (mMoveMode == PATH_LINE)
    {
        Ogre::Vector3 difference = mEndPoint - mStartPoint;
        mStartPoint = position;
        mEndPoint = mStartPoint + difference;
        mSoundMesh->setPathPosition(mStartPoint);
    }

    return true;
}

bool SoundEmitter::rotate(float yawDegrees, float pitchDegrees, float rollDegrees)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    Ogre::Vector3 orientation;
    mSoundMesh->rotate(yawDegrees, pitchDegrees, rollDegrees);
    mSoundMesh->getRotationEuler(&orientation);
    updateFMODRotation(orientation);

    return true;
}


bool SoundEmitter::getRotation(Ogre::Quaternion *rotation)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    mSoundMesh->getRotation(rotation);

    return true;
}


bool SoundEmitter::setRotation(Ogre::Quaternion rotation)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    Ogre::Vector3 orientation;
    mSoundMesh->setRotation(rotation);
    mSoundMesh->getRotationEuler(&orientation);
    updateFMODRotation(orientation);

    return true;
}

bool SoundEmitter::getRotation(Ogre::Vector3 *direction)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    Ogre::Quaternion orientation;

    mSoundMesh->getRotation(&orientation);
    *direction = orientation.zAxis();

    return true;
}

bool SoundEmitter::setRotation(Ogre::Vector3 direction)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    // Use a unit Y vector to generate a right vector orthogonal to the Y-Z plane
    Ogre::Vector3 wantedUp(Ogre::Vector3::UNIT_Y); 
    if (wantedUp.crossProduct(direction) == Ogre::Vector3::ZERO)
    {
        return false;
    }

    Ogre::Vector3 right = wantedUp.crossProduct(direction).normalisedCopy();
    Ogre::Vector3 up = direction.crossProduct(right).normalisedCopy(); 

    mSoundMesh->setRotation(Ogre::Quaternion(right, up, direction));
    updateFMODRotation(direction);

    return true;
}

bool SoundEmitter::updateFMODRotation(const Ogre::Vector3& orientation)
{
    if (mIs2D || !mIsDirectional)
    {
        return true;
    }

    FMOD_RESULT  result           = FMOD_OK;
    FMOD_VECTOR  fmodOrientation  = { -orientation.x, -orientation.y, -orientation.z };

    result = mFMODEvent->set3DAttributes(NULL, NULL, &fmodOrientation);
    if (result != FMOD_OK && result != FMOD_ERR_INVALID_HANDLE)
    {
        LogManager::getSingleton()->logFMODError(result);
        return false;
    }

    return true;
}


bool SoundEmitter::getFMODEventPath(QString *eventPath)
{
    *eventPath = mEventPath;

    return true;
}


bool SoundEmitter::showBoundingBox(bool show)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    return mSoundMesh->showBoundingBox(show);
}


bool SoundEmitter::getParameter(int index, FMOD::EventParameter **param) const
{
    mFMODEvent->getParameterByIndex(index, param); 
    return true;
}


bool SoundEmitter::getNumParams(int *numParams) const
{
    mFMODEvent->getNumParameters(numParams);
    return true;
}


bool SoundEmitter::setName(QString name)
{
    mName = name;
    return true;
}


bool SoundEmitter::getName(QString *name)
{
    *name = mName;
    return true;
}


bool SoundEmitter::setPathLine(const Ogre::Vector3& startPoint, const Ogre::Vector3& endPoint)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    if (mMoveMode != NO_MOVEMENT)
    {
        deletePath();
    }

    mMoving = true;
    mMoveMode = PATH_LINE;

    mStartPoint = startPoint;
    mStartPoint.y = mStartPoint.y < MINHEIGHT ? MINHEIGHT : startPoint.y;
    mEndPoint = endPoint;
    mEndPoint.y = mEndPoint.y < MINHEIGHT ? MINHEIGHT : endPoint.y;
    mLength = 2 * mEndPoint.distance(mStartPoint);
    mSoundMesh->drawLine(mStartPoint, mEndPoint);

    return true;
}


bool SoundEmitter::setPathCircle(const Ogre::Vector3& centrePoint, const Ogre::Vector3& startPosition)
{
    float difference;
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }
    
    if (mMoveMode != NO_MOVEMENT)
    {
        deletePath();
    }

    mMoving = true;
    mMoveMode = PATH_CIRCLE;

    /*
        The distance b/w the centre and the new position is the radius
        The angle b/w this line and the x axis is the initial 'angle' value
    */
    mCentre = centrePoint;
    mCentre.y = mCentre.y < MINHEIGHT ? MINHEIGHT : centrePoint.y;
    mRadius = centrePoint.distance(startPosition);
    mLength = mRadius * 2 * Ogre::Math::PI;

    difference = (centrePoint.x - startPosition.x) / mRadius;
    mProgress = acos(difference);

    if ((centrePoint.z - startPosition.z) > 0) // Compensate for arccos not covering the entire circle
    {
        mProgress *= -1;
    }

    mSoundMesh->drawCircle(mCentre, mRadius);

    return true;
}


bool SoundEmitter::setPathCircle(const Ogre::Vector3& centrePoint, float radius)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    if (mMoveMode != NO_MOVEMENT)
    {
        deletePath();
    }

    if (mMoveMode == PATH_LINE)
    {
        mProgress = 0;
    }

    mMoving = true;
    mMoveMode = PATH_CIRCLE;

    mRadius = radius;
    mCentre = centrePoint;
    mLength = mRadius * 2 * Ogre::Math::PI;

    mSoundMesh->drawCircle(mCentre, mRadius);

    return true;
}


bool SoundEmitter::getPathCircle(Ogre::Vector3 *centrePoint, float *radius)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    *centrePoint = mCentre;
    *radius = mRadius;

    return true;
}


bool SoundEmitter::getPathLine(Ogre::Vector3 *startPoint, Ogre::Vector3 *endPoint)
{
    if (mIs2D || mIsHeadRelative)
    {
        return true;
    }

    *startPoint = mStartPoint;
    *endPoint = mEndPoint;

    return true;
}