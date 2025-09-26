#include "property_sheet_widget.h"
#include "fmod_event.hpp"
#include "sound_manager.h"
#include "sound_emitter.h"

// Param Slider
#include "log_manager.h"

// Properties Sheet
#include <QVBoxLayout>
#include <QScrollBar>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>

// MultiWidget Item
#include <QHBoxLayout>

// PlayStop button
#include <QMap>

// 3D Coordinate Box
#include <QDoubleValidator>
#include <QKeyEvent>

// dirty flag
#include <QSettings>

// Paramater Slider
#include <QPushButton>
#include <QSpacerItem>

PropertySheetWidget::PropertySheetWidget(QWidget *parent) : QScrollArea(parent)
{
    mSelectedSoundEmitter = 0;
    mUserModification = true;

    /*
        Create the widgets
    */
    createGeneralSection();
    createMovementSection();
    createParamsSection();
    
    /*
        Add Items to layout
    */
    QVBoxLayout *layout = new QVBoxLayout(); 
    layout->addWidget(mGeneral);
    layout->addWidget(mMovement);
    layout->addWidget(mParams);
    layout->addStretch();

    layout->setContentsMargins(5, 5, 5, 5);
    layout->setSpacing(2);

    this->setFrameStyle(QFrame::NoFrame | QFrame::Plain);
    this->setWidgetResizable(true);
    QWidget *temp = new QWidget();
    temp->setLayout(layout);
    this->setWidget(temp);

    connect(SoundManager::getSingleton(), SIGNAL(selectionChanged()), this, SLOT(slotUpdatePropertySheet()));
    update();
}


void PropertySheetWidget::slotSectionSize()
{
    this->widget()->adjustSize();
    this->adjustSize();
    this->updateGeometry();
}


bool PropertySheetWidget::createGeneralSection()
{
    /*
        General Properties
    */
    mTextName     = new QLineEdit();
    //mTextName->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); //PAS
    mEventName    = new QLabel();
    mEventName->setWordWrap(true);

    mIsPlayingLabel = new QLabel("playing");
    	
    mIsPlayingButton = Utils::createPlayStopButton();

    mIsPlayingItem = new MultiWidgetItem(mIsPlayingButton, mIsPlayingLabel);

    mPositionItem = new CoordinateBox3D();
    mDirectionItem = new CoordinateBox3D();
    mGeneral = new CollapsibleSubsection("General");
    mGeneral->addWidget("Name", mTextName);
    mGeneral->addWidget("Event", mEventName);
    mGeneral->addWidget("State", mIsPlayingItem);
    mGeneral->addWidget("Position", mPositionItem);
    mGeneral->addWidget("Direction", mDirectionItem);

    connect(mTextName, SIGNAL(editingFinished()), this, SLOT(slotNameChanged()));
    connect(mIsPlayingButton, SIGNAL(clicked()),  this, SLOT(slotIsPlayingChanged()));

    connect(mPositionItem,  SIGNAL(valueChanged()), this, SLOT(slotPositionChanged()));
    connect(mDirectionItem, SIGNAL(valueChanged()), this, SLOT(slotDirectionChanged()));

    return true;
}

bool PropertySheetWidget::createMovementSection()
{
    /*
        Movement Properties
    */
    mMovementType = new QComboBox();
    //mMovementType->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred); //PAS
    mMovementType->addItem("None");
    mMovementType->addItem("Straight Line");
    mMovementType->addItem("Circular");
    mMovementType->setEditable(false);

    mIsMovingLabel = new QLabel("Moving");
    mIsMovingButton = Utils::createPlayStopButton();

    mIsMovingItem = new MultiWidgetItem(mIsMovingButton, mIsMovingLabel);
    mSpeedSpinBox = new QSpinBox();
    mSpeedSpinBox->setSingleStep(10);
    mSpeedSpinBox->setValue(10);
    mSpeedSpinBox->setMaximum(200);
    mSpeedSpinBox->setMinimum(0);

    // LINE PATH
    
    mStartPointItem = new CoordinateBox3D();
    mEndPointItem = new CoordinateBox3D();
    mCentrePointItem = new CoordinateBox3D();
    
    mRadius = new NumericTextBox("", new QDoubleValidator(this));
    
	
    mCreatePathButton = Utils::createAddButton();

    mMovement = new CollapsibleSubsection("Movement");
    mMovement->addWidget("Type", mMovementType);
    mMovement->addWidget("State", mIsMovingItem);
    mMovement->addWidget("Speed", mSpeedSpinBox);
    mMovement->addWidget("Radius", mRadius);
    mMovement->addWidget("Centre Point", mCentrePointItem);
    mMovement->addWidget("Start Point", mStartPointItem);
    mMovement->addWidget("End Point", mEndPointItem);
    mMovement->addWidget("Create Path", mCreatePathButton);

    //setTabOrder(mDirectionZ, mMovementType);
    setTabOrder(mMovementType, mIsMovingButton);
    setTabOrder(mIsMovingButton, mSpeedSpinBox);

    connect(mIsMovingButton, SIGNAL(clicked()), this, SLOT(slotIsMovingChanged()));
    connect(mSpeedSpinBox, SIGNAL(valueChanged(int)), this, SLOT(slotMoveSpeedChanged()));
    connect(mCreatePathButton, SIGNAL(clicked()), this, SLOT(slotCreatePath()));
    connect(mMovementType, SIGNAL(currentIndexChanged( int )), this, SLOT(slotUpdateMovementWidget()));

    return true;
}

bool PropertySheetWidget::createParamsSection()
{
    mParams = new CollapsibleSubsection("Parameters", 0);    
    return true;
}

bool PropertySheetWidget::update()
{
    if (mSelectedSoundEmitter) // Disconnect the old selected emitter's signal
    {
        disconnect(mSelectedSoundEmitter, SIGNAL(isPlayingChangedSignal()), this, SLOT(slotUpdateIsPlaying()) );
    }

    mUserModification = false;
    mSelectedSoundEmitter = SoundManager::getSingleton()->getSelectedSoundEmitter();

    if (!mSelectedSoundEmitter)
    {
        mGeneral->setExpandable(false);
        mMovement->setExpandable(false);
        mParams->setExpandable(false);        
        mParams->clearAllData();
    }
    else
    {
        bool is2D, isHeadRelative;
        mGeneral->setExpandable(true);
        mSelectedSoundEmitter->getIs2D(&is2D);
        mSelectedSoundEmitter->getIsHeadRelative(&isHeadRelative);
        mMovement->setExpandable(!(is2D || isHeadRelative));
        updateGeneralSection();
        updateMovementSection();
        updateParamsSection();
        connect(mSelectedSoundEmitter, SIGNAL(isPlayingChangedSignal()) , this, SLOT(slotUpdateIsPlaying()) );
    }

    mUserModification = true;

    return true;
}


/*
        Get data from sound emitter
*/
bool PropertySheetWidget::updateGeneralSection()
{
    bool is2D, isDirectional;
    Ogre::Vector3 position, direction;

    // Name
    QString soundEmitterName;
    mSelectedSoundEmitter->getName(&soundEmitterName);
    mTextName->setText(soundEmitterName);

    // Event
    QString eventPath;
    mSelectedSoundEmitter->getFMODEventPath(&eventPath);
    mEventName->setText(eventPath);

    // State
    slotUpdateIsPlaying();

    mSelectedSoundEmitter->getIs2D(&is2D);
    mGeneral->setWidgetVisible(mPositionItem, !is2D);
    
    if (!is2D)
    {
        // Position
        mSelectedSoundEmitter->getPosition(&position);
        mPositionItem->setX(position.x);
        mPositionItem->setY(position.y);
        mPositionItem->setZ(position.z);
    }

    mSelectedSoundEmitter->getIsDirectional(&isDirectional);
    mGeneral->setWidgetVisible(mDirectionItem, isDirectional);
    
    if (isDirectional)
    {
        // Direction
        mSelectedSoundEmitter->getRotation(&direction);
        mDirectionItem->setX(direction.x);
        mDirectionItem->setY(direction.y);
        mDirectionItem->setZ(direction.z);
    }

    return true;
}

bool PropertySheetWidget::updateMovementSection()
{
    MovementType type;

    mSelectedSoundEmitter->getMovementMode(&type);

    if (type == NO_MOVEMENT)
    {
        Ogre::Vector3 position;

        mMovementEnabled = false;
        mMovementType->setCurrentIndex(0); 
        mSelectedSoundEmitter->getPosition(&position);
        mStartPointItem->setX(position.x);
        mStartPointItem->setY(position.y);
        mStartPointItem->setZ(position.z);
        mEndPointItem->setX(position.x);
        mEndPointItem->setY(position.y);
        mEndPointItem->setZ(position.z);
        mCentrePointItem->setX(position.x);
        mCentrePointItem->setY(position.y);
        mCentrePointItem->setZ(position.z);
        mRadius->setValue(10.0f);
    }
    else 
    {   
        mMovementEnabled = true;
        slotIsMovingChanged();
        slotMoveSpeedChanged();

        if (type == PATH_LINE)
        {
            Ogre::Vector3 start, end;

            mMovementType->setCurrentIndex(1);
            mSelectedSoundEmitter->getPathLine(&start, &end);
            mStartPointItem->setX(start.x);
            mStartPointItem->setY(start.y);
            mStartPointItem->setZ(start.z);
            mEndPointItem->setX(end.x);
            mEndPointItem->setY(end.y);
            mEndPointItem->setZ(end.z);
        }
        else if (type == PATH_CIRCLE)
        {
            Ogre::Vector3 centre;
            float radius;

            mMovementType->setCurrentIndex(2);
            mSelectedSoundEmitter->getPathCircle(&centre, &radius);

            mCentrePointItem->setX(centre.x);
            mCentrePointItem->setY(centre.y);
            mCentrePointItem->setZ(centre.z);
            mRadius->setValue(radius);
        }
    }

    slotUpdateMovementWidget();

    return true;
}

void PropertySheetWidget::slotUpdateMovementWidget()
{
    if (mMovementType->currentIndex() == NO_MOVEMENT)
    {
        mMovement->setWidgetVisible(mStartPointItem, false);
        mMovement->setWidgetVisible(mEndPointItem, false);
        mMovement->setWidgetVisible(mCentrePointItem, false);
        mMovement->setWidgetVisible(mRadius, false);
        mMovement->setWidgetVisible(mSpeedSpinBox, false);
        mMovement->setWidgetVisible(mIsMovingItem, false);
    }
    else if (mMovementType->currentIndex() == PATH_LINE)
    {
        mMovement->setWidgetVisible(mStartPointItem, true);
        mMovement->setWidgetVisible(mEndPointItem, true);
        mMovement->setWidgetVisible(mCentrePointItem, false);
        mMovement->setWidgetVisible(mRadius, false);
        mMovement->setWidgetVisible(mSpeedSpinBox, true);
        mMovement->setWidgetVisible(mIsMovingItem, mMovementEnabled);
    }
    else if (mMovementType->currentIndex() == PATH_CIRCLE)
    {
        mMovement->setWidgetVisible(mStartPointItem, false);
        mMovement->setWidgetVisible(mEndPointItem, false);
        mMovement->setWidgetVisible(mCentrePointItem, true);
        mMovement->setWidgetVisible(mRadius, true);
        mMovement->setWidgetVisible(mSpeedSpinBox, true);
        mMovement->setWidgetVisible(mIsMovingItem, mMovementEnabled);
    }
}

bool PropertySheetWidget::updateParamsSection()
{
    int numParams = 0;
    QWidget *lastTabItem = mCreatePathButton;
    
    mParams->clearAllData();
    mSelectedSoundEmitter->getNumParams(&numParams);

    if (numParams == 0)
    {
        mParams->setExpandable(false);
        return true; //false?
    }

    mParams->setExpandable(true);
    mParamItem.resize(numParams);

    for (int paramIndex = 0; paramIndex < numParams; ++paramIndex)
    {
        // get param
        FMOD::EventParameter *param;
        char *paramName;

        mSelectedSoundEmitter->getParameter(paramIndex, &param);
        mParamItem[paramIndex] = new ParameterSlider(param);
        //mParamItem[paramIndex]->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        param->getInfo(0, &paramName);
        mParams->addWidget(QString(paramName), mParamItem[paramIndex]);
    }
    
    //setTabOrder(lastTabItem, mTextName);

    return true;
}

/*
            Set data for sound emiter
*/

void PropertySheetWidget::slotUpdatePropertySheet()
{
    update();
}

void PropertySheetWidget::slotNameChanged()
{
    if(mUserModification && !mTextName->text().compare("") || !SoundManager::getSingleton()->setSoundEmitterName(mSelectedSoundEmitter, mTextName->text()))
    {
        //new name is not unique, set to old name
        QString name;
        mSelectedSoundEmitter->getName(&name);
        mTextName->setText(name);
        
        dirty();
    }
}

void PropertySheetWidget::slotIsPlayingChanged()
{
    if(mUserModification)
    {
        // Clicking the button toggles the checked state. (checked = playing)
        if (mIsPlayingButton->isChecked())
        {
            mSelectedSoundEmitter->play();
        }
        else
        {
            mSelectedSoundEmitter->stop();
        }
        
        dirty();
    }
    
    slotUpdateIsPlaying(); //This is also called by the emitter call back.
}

void PropertySheetWidget::slotUpdateIsPlaying()
{
    PlayState state;

    mSelectedSoundEmitter->isPlaying(&state);
    if (state == STATE_PLAYING)
    {
        mIsPlayingLabel->setText("Playing");
        mIsPlayingButton->setChecked(true);
    }
    else if (state == STATE_PLAYING_NO_CHANNELS)
    {
        mIsPlayingLabel->setText("No active channels");
        mIsPlayingButton->setChecked(true);
    }
    else if (state == STATE_WAITING)
    {
        mIsPlayingLabel->setText("Waiting");
        mIsPlayingButton->setChecked(true);
    }
    else
    {
        mIsPlayingLabel->setText("Stopped");
        mIsPlayingButton->setChecked(false);
    }
}

void PropertySheetWidget::slotPositionChanged()
{
    if(mUserModification)
    {
        Ogre::Vector3 position = Ogre::Vector3::ZERO;

        position.x = mPositionItem->getX();
        position.y = mPositionItem->getY();
        position.z = mPositionItem->getZ();
        mSelectedSoundEmitter->setPosition(&position);
        //PAS position is limited so it might have changed.
        mPositionItem->setX( position.x );
        mPositionItem->setY( position.y );
        mPositionItem->setZ( position.z );

        dirty();
    }
}

void PropertySheetWidget::slotDirectionChanged()
{
    if(mUserModification)
    {
        Ogre::Vector3 direction = Ogre::Vector3::ZERO;

        direction.x = mDirectionItem->getX();
        direction.y = mDirectionItem->getY();
        direction.z = mDirectionItem->getZ();

        direction.normalise();
        float length = direction.length();

        if(fabs(length - 1) < 0.00000001) //approx. equal to one
        {
            mSelectedSoundEmitter->setRotation(direction);
        }
        
        mDirectionItem->setX(direction.x);
        mDirectionItem->setY(direction.y);
        mDirectionItem->setZ(direction.z);

        dirty();
    }
}

void PropertySheetWidget::slotIsMovingChanged()
{
    bool isMoving = 0;
    mSelectedSoundEmitter->isMoving(&isMoving);

    if(mUserModification)
    {
        isMoving = !isMoving;
        mSelectedSoundEmitter->setIsMoving(isMoving);  
        
        dirty();
    }

    if (isMoving) //TODO: change emitter->isMoving() to button->isChecked()
    {
        mIsMovingLabel->setText("Moving");
        mIsMovingButton->setChecked(true);
    }
    else
    {
        mIsMovingLabel->setText("Stationary");
        mIsMovingButton->setChecked(false);
    }
}

void PropertySheetWidget::slotMoveSpeedChanged()
{
    if (mSelectedSoundEmitter)
    {
        float moveSpeed;

        if(mUserModification)
        {
            moveSpeed = (float)mSpeedSpinBox->value();
            mSelectedSoundEmitter->setMoveSpeed(moveSpeed);
            
            dirty();
        }
        
        if (mMovementEnabled)
        {
            mSelectedSoundEmitter->getMoveSpeed(&moveSpeed);
            mSpeedSpinBox->setValue((int)moveSpeed);
        }
    }
}

void PropertySheetWidget::slotCreatePath()
{
    if (!mMovementType->currentText().compare("Straight Line"))
    {
        Ogre::Vector3 start, end;
        float speed;//PAS
        start.x = mStartPointItem->getX();
        start.y = mStartPointItem->getY();
        start.z = mStartPointItem->getZ();
        end.x = mEndPointItem->getX();
        end.y = mEndPointItem->getY();
        end.z = mEndPointItem->getZ();
        speed = (float)mSpeedSpinBox->value();//PAS

        if (start != end)
        {
            mSelectedSoundEmitter->setPathLine(start, end);
            mSelectedSoundEmitter->setMoveSpeed(speed);//PAS
            mUserModification = false;
            updateMovementSection();
            mUserModification = true;
        }
    }
    else if (!mMovementType->currentText().compare("Circular"))
    {
        Ogre::Vector3 centre;
        float radius;
        float speed;//PAS
        
        centre.x = mCentrePointItem->getX();
        centre.y = mCentrePointItem->getY();
        centre.z = mCentrePointItem->getZ();
        radius = mRadius->getValue();
        speed = (float)mSpeedSpinBox->value();//PAS

        if(radius > 0)
        {
            mSelectedSoundEmitter->setPathCircle(centre, radius);
            mSelectedSoundEmitter->setMoveSpeed(speed);//PAS
            mUserModification = false;
            updateMovementSection();
            mUserModification = true;
        }
    }

    dirty();
}

void PropertySheetWidget::dirty()
{
    static QSettings settings("FMOD", "FMOD Sandbox");
    settings.setValue("dirty", 1);
}


/*
 *    ###  Parameter Slider  ### 
 *
 */
ParameterSlider::ParameterSlider(FMOD::EventParameter *parameter) : EnhancedSlider()
{
    float currentValue, seekSpeed;
    QPushButton *keyoffButton = new QPushButton("Key Off");
    QSpacerItem *spacer = new QSpacerItem(5, 1);
    keyoffButton->resize(35, 20);
    mParameter = parameter;
    ERRCHECK(mParameter->getRange(&mMinValue, &mMaxValue));
    ERRCHECK(mParameter->getValue(&currentValue));
    ERRCHECK(mParameter->getSeekSpeed(&seekSpeed));
    mSeeking = (seekSpeed != 0);

    this->layout()->addItem(spacer);
    this->layout()->addWidget(keyoffButton);
    init(mMinValue, mMaxValue, currentValue); 
	    
    connect(this, SIGNAL(valueChanged(float)), this, SLOT(slotUpdateParameter(float)));
    connect(SoundManager::getSingleton(), SIGNAL(eventSystemUpdated()), this, SLOT(slotRefreshVelocityParamter()));
    connect(keyoffButton, SIGNAL(clicked()), this, SLOT(slotKeyoff()));
}

void ParameterSlider::slotKeyoff()
{
    ERRCHECK(mParameter->keyOff());
}

void ParameterSlider::slotRefreshVelocityParamter()
{
    /*
          This is used to keep the slider in sync with the 'velocity' and 'distance'
        parameters which change value automatically.
    */
    float value;

    if (mParameter->setUserData(0) == FMOD_ERR_INVALID_HANDLE)
    {
        return; //PAS
    }

    ERRCHECK(mParameter->getValue(&value));    

    if (!mSeeking)
    {
        this->setSliderValue(value);
    }
    else
    {
        // Move a marker to show where the real param is.
        this->setMarkerValue(value);
    }
}

void ParameterSlider::slotUpdateParameter(float value)
{
    ERRCHECK(mParameter->setValue(value));
}

/*
 *    ###  MULTI WIDGET ITEM  ### 
 *
 */
MultiWidgetItem::MultiWidgetItem(QWidget *widget1, QWidget *widget2, QWidget *widget3, QWidget *widget4, QWidget *widget5, QWidget *widget6, QWidget *parent)
{
    QHBoxLayout *hbox = new QHBoxLayout();
    hbox->addWidget(widget1, 0, Qt::AlignLeft);
    hbox->addWidget(widget2, 0, Qt::AlignLeft);
    hbox->setContentsMargins(0, 0, 0, 0);
    hbox->setSpacing(16);

    if(widget3)
    {
        hbox->addWidget(widget3, 0, Qt::AlignLeft);
    }
    
    if(widget4)
    {
        hbox->addWidget(widget4, 0, Qt::AlignLeft);
    }
    
    if(widget5)
    {
        hbox->addWidget(widget5, 0, Qt::AlignLeft);
    }

    if(widget6)
    {
        hbox->addWidget(widget6, 0, Qt::AlignLeft);
    }

    hbox->addStretch();
    setLayout(hbox);
}


CoordinateBox3D::CoordinateBox3D()
{
    QHBoxLayout *hbox = new QHBoxLayout();
    hbox->setContentsMargins(0, 0, 0, 0);
    hbox->setSpacing(2);

    mValidator = new QDoubleValidator(this);
    mValidator->setDecimals(numberOfDecimalPlaces);

    mPositionX     = new NumericTextBox("X", mValidator);
    mPositionY     = new NumericTextBox("Y", mValidator);
    mPositionZ     = new NumericTextBox("Z", mValidator);

    hbox->addWidget(mPositionX, 0, Qt::AlignLeft);
    hbox->addWidget(mPositionY, 0, Qt::AlignLeft);
    hbox->addWidget(mPositionZ, 0, Qt::AlignLeft);

    this->setLayout(hbox);

    connect(this,        SIGNAL(editingFinished()), this, SIGNAL(valueChanged()));
    connect(mPositionX,  SIGNAL(editingFinished()), this, SIGNAL(valueChanged()));
    connect(mPositionY,  SIGNAL(editingFinished()), this, SIGNAL(valueChanged()));
    connect(mPositionZ,  SIGNAL(editingFinished()), this, SIGNAL(valueChanged()));
}

void CoordinateBox3D::focusOutEvent(QFocusEvent *event)
{
    emit valueChanged();
}

void CoordinateBox3D::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Enter)
    {
        emit valueChanged();
    }
}

float CoordinateBox3D::getX() const
{
    return mPositionX->getValue();
}

float CoordinateBox3D::getY() const
{
    return mPositionY->getValue();
}

float CoordinateBox3D::getZ() const
{
    return mPositionZ->getValue();
}

void CoordinateBox3D::setX(const float value)
{
    mPositionX->setValue(value);
}

void CoordinateBox3D::setY(const float value)
{
    mPositionY->setValue(value);
}

void CoordinateBox3D::setZ(const float value)
{
    mPositionZ->setValue(value);
}



