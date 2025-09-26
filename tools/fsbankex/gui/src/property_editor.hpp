#ifndef PROPERTY_EDITOR_HPP
#define PROPERTY_EDITOR_HPP

#include <QWidget>

class QLineEdit;
class QComboBox;
class QGroupBox;
class QStackedWidget;
class QPushButton;


namespace FSBANK
{
    class EnhancedSlider;
    class SoundBank;
    class ConditionalCheckBox;
    class SoundProfile;
    class EnhancedDirectoryLineEdit;


    class PropertyEditor : public QWidget
    {
        Q_OBJECT
        
        class BitrateEditor : public QWidget
        {
        public:
            BitrateEditor(PropertyEditor *parent);
            EnhancedSlider *mBitrate;
        };
        
        class QualityEditor : public QWidget
        {
        public:
            QualityEditor(PropertyEditor *parent);
            EnhancedSlider *mQuality;
        };
        
        class SampleRateEditor : public QWidget
        {
        public:
            SampleRateEditor(PropertyEditor *parent);
            EnhancedSlider *mDummySlider;
        };

    public:
        PropertyEditor(QWidget *parent = NULL);
        void setCurrentSoundBank(const SoundBank *bank);

    private:
        static const float QUALITY_TO_BITRATE;

        void resetBankPathControls(const SoundBank *bank);

        QLineEdit         *mBankNameText;
        EnhancedDirectoryLineEdit *mBankOutputLocationText;
        QComboBox         *mProfileCombo;

        QGroupBox         *mProfileGroupBox;
        QComboBox         *mFormatCombo;

        QStackedWidget    *mEditorStack;
        BitrateEditor     *mBitrateEditor;
        QualityEditor     *mQualityEditor;
        SampleRateEditor  *mSampleRateEditor;

        //flags
        QGroupBox           *mFlagGroupBox;
        ConditionalCheckBox *mSyncPoints;
        ConditionalCheckBox *mLoop;
        ConditionalCheckBox *mFilterHiFreq;
        ConditionalCheckBox *mSeek;
        ConditionalCheckBox *mInterleave;
        ConditionalCheckBox *mOptimizeSampleRate;
        ConditionalCheckBox *mEmbedFileNames;

        void updateProfileControls(const SoundProfile& profile);

    protected slots:
        void propertyChanged();

        //void resetProfile();

        void setBankOutputPath();

        void setBitrate(float value);
        void setQuality(float value);
        void setSyncPoints(int value);
        void setLoop(int value);
        void setFilterHiFreq(int value);
        void setSeek(int value);
        void setInterleave(int value);
        void setOptimizeSampleRate(int value);
        void setEmbedFileNames(int value);        
    };
}

#endif //PROPERTY_EDITOR_HPP