#ifndef PROPERTY_SHEET_WIDGET_H
#define PROPERTY_SHEET_WIDGET_H

#include <QScrollArea>
#include "collapsible_subsection.h"
#include "sound_emitter.h"

#define numberOfDecimalPlaces 4

class QLabel;
class QLineEdit;
class QSpinBox;
class QComboBox;
class QDoubleValidator;
class MultiWidgetItem;
class NumericTextBox;
class ParameterSlider;
class SoundEmitter;
class CoordinateBox3D;


class PropertySheetWidget : public QScrollArea
{
     Q_OBJECT

public:
     PropertySheetWidget(QWidget *parent = 0);
     bool update();

private:

    SoundEmitter            *mSelectedSoundEmitter;
    bool                     mUserModification;
    unsigned int             mMaxSize;
    bool                     mMovementEnabled;

    // General Properties
    CollapsibleSubsection   *mGeneral;
    QLineEdit               *mTextName;
    QLabel                  *mEventName;

    MultiWidgetItem         *mIsPlayingItem;
    QLabel                  *mIsPlayingLabel;
    PixmapButton            *mIsPlayingButton;
    CoordinateBox3D         *mPositionItem;
    CoordinateBox3D         *mDirectionItem;

    // Movement Properties
    CollapsibleSubsection   *mMovement;

    QComboBox               *mMovementType;

    MultiWidgetItem         *mIsMovingItem;
    QLabel                  *mIsMovingLabel;
    PixmapButton            *mIsMovingButton;

    QSpinBox                *mSpeedSpinBox;
    // LINE PATH
    CoordinateBox3D         *mStartPointItem;
    CoordinateBox3D         *mEndPointItem;
    // CIRCLE PATH
    CoordinateBox3D         *mCentrePointItem;
    NumericTextBox          *mRadius;

    PixmapButton            *mCreatePathButton;


    // Parameters
    CollapsibleSubsection           *mParams;
    std::vector<ParameterSlider*>    mParamItem; 
 
    bool createGeneralSection();
    bool createMovementSection();
    bool createParamsSection();

    bool updateGeneralSection();
    bool updateMovementSection();
    bool updateParamsSection();

    //void resizeEvent(QResizeEvent *evt);

    bool getVectorFromString(QString string, Ogre::Vector3 *vector);
    bool getFloatFromString(QString string, float *value);
    
    void dirty();
public slots:        
    void slotUpdatePropertySheet();
    void slotSectionSize();

private slots:
    // General
    void slotNameChanged();
    void slotIsPlayingChanged();
    void slotUpdateIsPlaying();
    void slotPositionChanged();
    void slotDirectionChanged();
    // Movement
    void slotIsMovingChanged();
    void slotMoveSpeedChanged();
    void slotCreatePath();
    void slotUpdateMovementWidget();

};

class ParameterSlider : public EnhancedSlider
{
    Q_OBJECT
public:
    ParameterSlider(FMOD::EventParameter *parameter);

protected:
    FMOD::EventParameter    *mParameter;
    bool                     mSeeking;
    float                    mSeekValue;

private slots:
    void slotUpdateParameter(float value);
    void slotRefreshVelocityParamter();
    void slotKeyoff();
};

class MultiWidgetItem : public QWidget
{
    Q_OBJECT

public:
    MultiWidgetItem(QWidget *widget1, QWidget *widget2, QWidget *widget3 = 0, QWidget *widget4 = 0, QWidget *widget5 = 0, QWidget *widget6 = 0, QWidget *parent = 0);
};

class CoordinateBox3D : public QWidget
{
    Q_OBJECT

public:
    CoordinateBox3D();
    float getX() const;
    float getY() const;
    float getZ() const;
    void setX(const float value);
    void setY(const float value);
    void setZ(const float value);

private:
    NumericTextBox      *mPositionX;
    NumericTextBox      *mPositionY;
    NumericTextBox      *mPositionZ;
    QDoubleValidator    *mValidator;

    void focusOutEvent(QFocusEvent *event);
    void keyPressEvent(QKeyEvent *event);

signals:
    void valueChanged();
    void editingFinished();
};

#endif


