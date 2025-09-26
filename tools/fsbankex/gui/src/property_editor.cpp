#include "property_editor.hpp"

#include "workspace.hpp"
#include "utility_functions.hpp"
#include "utility_widgets.hpp"
#include "logger.hpp"
#include "xml_stream_iterator.hpp"
#include "build_system.hpp"

#include "fsbank.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QDirModel>
#include <QComboBox>
#include <QGroupBox>
#include <QStackedWidget>
#include <QPushButton>
#include <QFileDialog>
#include <QXmlStreamWriter>




namespace FSBANK
{
/*static*/ const float PropertyEditor::QUALITY_TO_BITRATE = 3.2f;
    
PropertyEditor::BitrateEditor::BitrateEditor(PropertyEditor *parent)
{
    QVBoxLayout *layout = new QVBoxLayout();
    mBitrate = new EnhancedSlider(SoundProfile::MIN_QUALITY * QUALITY_TO_BITRATE, SoundProfile::MAX_QUALITY * QUALITY_TO_BITRATE, 96.f, 99, 1);
    Q_CONNECT(mBitrate, SIGNAL(valueChanged(float)), parent, SLOT(setBitrate(float)));
    layout->addWidget(new QLabel("Bitrate kbit/s"));
    layout->addWidget(mBitrate);
    setLayout(layout);
}

PropertyEditor::QualityEditor::QualityEditor(PropertyEditor *parent)
{
    QVBoxLayout *layout = new QVBoxLayout();
    mQuality = new EnhancedSlider(SoundProfile::MIN_QUALITY, SoundProfile::MAX_QUALITY, 75.f, 100, 0);
    Q_CONNECT(mQuality, SIGNAL(valueChanged(float)), parent, SLOT(setQuality(float)));
    layout->addWidget(new QLabel("Quality"));
    layout->addWidget(mQuality);
    setLayout(layout);
}

PropertyEditor::SampleRateEditor::SampleRateEditor(PropertyEditor *parent)
{
    QVBoxLayout *layout = new QVBoxLayout();
    layout->addWidget(new QLabel("Quality N/A"));
    mDummySlider = new EnhancedSlider(1, 0);
    mDummySlider->setValue(1.f);
    mDummySlider->setEnabled(false);
    layout->addWidget(mDummySlider);
    setLayout(layout);    
}

PropertyEditor::PropertyEditor(QWidget *parent) : QWidget(parent)
{
    /*
        Create Widget
    */
    QVBoxLayout *mainLayout = new QVBoxLayout();

    mBankNameText = new QLineEdit();
    mBankOutputLocationText = new EnhancedDirectoryLineEdit();
    
    // Profile Combo
#if PROFILE_SELECTOR
    mProfileCombo = new QComboBox();
    QHBoxLayout *profileComboLayout = new QHBoxLayout();
    profileComboLayout->addWidget(mProfileCombo);
    profileComboLayout->addStretch(1);
#endif

    // Format Combo
    mFormatCombo = new QComboBox();

    // Populate with all formats
    for (int i = 0; i < FSBANK_FORMAT_MAX; ++i)
    {
        FSBANK_FORMAT format = static_cast<FSBANK_FORMAT>(i);

        mFormatCombo->addItem( formatToString(format) );
    }

    mFormatCombo->setEditable(false);
    Q_CONNECT(mFormatCombo, SIGNAL(activated(int)), this, SLOT(propertyChanged()));
    QHBoxLayout *formatComboLayout = new QHBoxLayout();
    formatComboLayout->addWidget(mFormatCombo);
    formatComboLayout->addStretch(3);

    // Editor Stack Widgets (slider)
    mBitrateEditor = new BitrateEditor(this);
    mQualityEditor = new QualityEditor(this);
    mSampleRateEditor = new SampleRateEditor(this);

    mEditorStack = new QStackedWidget();
    mEditorStack->addWidget(mSampleRateEditor);
    mEditorStack->addWidget(mBitrateEditor);
    mEditorStack->addWidget(mQualityEditor);

    // Flag Groupbox
    mSyncPoints         = new ConditionalCheckBox("Encode sync points");
    Q_CONNECT(mSyncPoints,          SIGNAL(stateChanged(int)), this, SLOT(setSyncPoints(int)));

    mLoop               = new ConditionalCheckBox("Enable looping");
    Q_CONNECT(mLoop,                SIGNAL(stateChanged(int)), this, SLOT(setLoop(int)));

    mFilterHiFreq       = new ConditionalCheckBox("Filter high frequencies");
    Q_CONNECT(mFilterHiFreq,        SIGNAL(stateChanged(int)), this, SLOT(setFilterHiFreq(int)));

    mSeek               = new ConditionalCheckBox("Enable seeking");
    Q_CONNECT(mSeek,                SIGNAL(stateChanged(int)), this, SLOT(setSeek(int)));

    mInterleave         = new ConditionalCheckBox("Interleave multichannel");
    Q_CONNECT(mInterleave,          SIGNAL(stateChanged(int)), this, SLOT(setInterleave(int)));

    mOptimizeSampleRate = new ConditionalCheckBox("Optimize sample rate");
    Q_CONNECT(mOptimizeSampleRate,  SIGNAL(stateChanged(int)), this, SLOT(setOptimizeSampleRate(int)));

    mEmbedFileNames    = new ConditionalCheckBox("Embed file names");
    Q_CONNECT(mEmbedFileNames,     SIGNAL(stateChanged(int)), this, SLOT(setEmbedFileNames(int)));

    mFlagGroupBox = new QGroupBox("Settings");
    QVBoxLayout *flagLayout = new QVBoxLayout();
    mFlagGroupBox->setLayout(flagLayout);
    flagLayout->addWidget(mSyncPoints);
    flagLayout->addWidget(mOptimizeSampleRate);
    flagLayout->addWidget(mLoop);
    flagLayout->addWidget(mFilterHiFreq);
    flagLayout->addWidget(mSeek);
    flagLayout->addWidget(mInterleave);
    flagLayout->addWidget(mEmbedFileNames);
    flagLayout->addStretch(1);

    // Profile Groupbox
    mProfileGroupBox = new QGroupBox("Profile");
    QVBoxLayout *profileLayout = new QVBoxLayout();
    mProfileGroupBox->setLayout(profileLayout);
#if PROFILE_SELECTOR
    profileLayout->addWidget(mProfileCombo);
#endif
    profileLayout->addWidget(new QLabel("Format"));
    profileLayout->addLayout(formatComboLayout);
    profileLayout->addWidget(mEditorStack);
    profileLayout->addWidget(mFlagGroupBox);
    profileLayout->addStretch(1);

    // Main Layout
    mainLayout->addWidget(new QLabel("Output file"));    
    mainLayout->addWidget(mBankNameText);
    mainLayout->addWidget(new QLabel("Output directory"));
    mainLayout->addWidget(mBankOutputLocationText);
    mainLayout->addWidget(mProfileGroupBox);
    setLayout(mainLayout);

    setCurrentSoundBank(NULL);
    propertyChanged();

    QWidget::setMinimumWidth(200);
}

void PropertyEditor::propertyChanged()
{
    int index = mFormatCombo->currentIndex();
    FSBANK_FORMAT format = stringToFormat(mFormatCombo->itemText(index));
    FSBANK_FORMATTYPE type = getFormatType(format);

    switch (type)
    {
    case FSBANK_FORMATTYPE_BITRATE:
        mEditorStack->setCurrentWidget(mBitrateEditor);
        break;
    case FSBANK_FORMATTYPE_QUALITY:
        mEditorStack->setCurrentWidget(mQualityEditor);
        break;
    case FSBANK_FORMATTYPE_SAMPLERATE:
        mEditorStack->setCurrentWidget(mSampleRateEditor);
        break;
    }

    // set which flag checkboxes are Enabled
    mOptimizeSampleRate->setEnabled(type == FSBANK_FORMATTYPE_SAMPLERATE);
    mFilterHiFreq->setEnabled(format == FSBANK_FORMAT_XMA);
    mSeek->setEnabled(format == FSBANK_FORMAT_XMA);
    mInterleave->setEnabled(format == FSBANK_FORMAT_VAG ||
                            format == FSBANK_FORMAT_GCADPCM );

    /*
        Make sure the negative format specific flags:
            'dont interleave', 'disable seeking'
        are set to true when they're disabled
    */
    if (format != FSBANK_FORMAT_XMA && 
        Workspace::instance().getFirstBank() != NULL)
    {
        mSeek->setChecked(true);
    }
    if (format != FSBANK_FORMAT_VAG && 
        format != FSBANK_FORMAT_GCADPCM && 
        Workspace::instance().getFirstBank() != NULL)
    {
        mInterleave->setChecked(true);
    }

    if (!Workspace::instance().isEmpty())
    {
        Workspace::instance().getFirstBank()->profile().setFormat(format);
    }
}

void PropertyEditor::setBankOutputPath()
{
    //todo: reset if invalid path!
    QString fileName = mBankNameText->text();
    QString path = mBankOutputLocationText->path() + '/' + fileName;    
    SoundBank *bank = Workspace::instance().getFirstBank();
    QRegExp illegalFileChars("[\\/\\\\:*?\"<>]");
    QRegExp illegalPathChars("[*?\"<>]");

    if ( illegalFileChars.indexIn(fileName) != -1)
    {
        PRINT_ERR( "File name '%s' contains illegal characters", fileName.toAscii().constData() );
        resetBankPathControls( bank );
    }
    else if ( illegalPathChars.indexIn(path) != -1 )
    {
        PRINT_ERR( "Path '%s' contains illegal characters", path.toAscii().constData() );
        resetBankPathControls( bank );
    }
    else
    {
        bank->setOutputFilePath(path);
    }    
}

void PropertyEditor::setBitrate(float value)
{
    if (mEditorStack->currentWidget() == mBitrateEditor)
    {
        Workspace::instance().getFirstBank()->profile().setQuality( roundNearest(value / QUALITY_TO_BITRATE) );
    }
}

void PropertyEditor::setQuality(float value)
{
    if (mEditorStack->currentWidget() == mQualityEditor)
    {
        Workspace::instance().getFirstBank()->profile().setQuality(value);
    }
}

void PropertyEditor::setSyncPoints(int value)
{
    if ( mSyncPoints->isEnabled() )
    {
        //'disable syncpoints' is negative
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_DISABLESYNCPOINTS, !enabled);
    }
}

void PropertyEditor::setLoop(int value)
{
    if ( mLoop->isEnabled() )
    {
        //'don't loop' is negative
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_DONTLOOP, !enabled);
    }
}

void PropertyEditor::setFilterHiFreq(int value)
{
    if ( mFilterHiFreq->isEnabled() )
    {
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_FILTERHIGHFREQ, enabled);
    }
}

void PropertyEditor::setSeek(int value)
{
    if ( mSeek->isEnabled() )
    {
        //'disable seeking' is negative
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_DISABLESEEKING, !enabled);
    }
}

void PropertyEditor::setInterleave(int value)
{
    if ( mInterleave->isEnabled() )
    {
        //'don't interleave' is negative
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_DONTINTERLEAVE, !enabled);
    }
}

void PropertyEditor::setOptimizeSampleRate(int value)
{
    if ( mOptimizeSampleRate->isEnabled() )
    {
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_OPTIMIZESAMPLERATE, enabled);
    }
}

void PropertyEditor::setEmbedFileNames(int value)
{
    if ( mEmbedFileNames->isEnabled() )
    {
        // 'don't write names' is negative
        bool enabled = (value != 0);
        Workspace::instance().getFirstBank()->profile().setBuildFlag(FSBANK_BUILD_FSB5_DONTWRITENAMES, !enabled);
    }
}

void PropertyEditor::setCurrentSoundBank(const SoundBank *bank)
{
    if (bank == NULL)
    {
        setEnabled(false);
        return;
    }

    setEnabled(true);

    resetBankPathControls(bank);
    updateProfileControls(bank->profile());
}

void PropertyEditor::resetBankPathControls(const SoundBank *bank)
{
    // Disconnect the signals before modifying the properties
    disconnect(mBankNameText, SIGNAL(textEdited(const QString&)), this, SLOT(setBankOutputPath()));
    disconnect(mBankOutputLocationText, SIGNAL(pathChanged(const QString&)), this, SLOT(setBankOutputPath()));

    QString fullFileName = bank->fileName();
    if (!bank->fileType().isEmpty())
    {
        fullFileName += '.' + bank->fileType();
    }
    mBankNameText->setText(fullFileName);
    mBankOutputLocationText->setPath( bank->fileLocation(), false );
    
    Q_CONNECT(mBankNameText, SIGNAL(textEdited(const QString&)), this, SLOT(setBankOutputPath()));
    Q_CONNECT(mBankOutputLocationText, SIGNAL(pathChanged(const QString&)), this, SLOT(setBankOutputPath()));
}


void PropertyEditor::updateProfileControls(const SoundProfile& profile)
{
    //update format combobox
    QString formatString = formatToString(profile.format());
    int index = 0;
    while(mFormatCombo->itemText(index) != formatString)            
    {
        ++index;
        if (index >= mFormatCombo->count())
        {
            Q_ASSERT(false);
            PRINT_ERR("couldn't identify format %s", formatString.toAscii().constData());
            return;
        }
    }
    mFormatCombo->setCurrentIndex(index);
    propertyChanged(); //PAS is this called automatically?

    int quality = profile.quality();
    //update bitrate editor
    mBitrateEditor->mBitrate->setValue(quality * QUALITY_TO_BITRATE);

    //update quality editor
    mQualityEditor->mQuality->setValue(quality);

    //update flags - negate the negative flags like "don't" and "disable"
    const BuildFlags& flags = profile.buildFlags();
    mSyncPoints->setChecked(!flags.getDisableSyncPoints());
    mLoop->setChecked(!flags.getDontLoop());
    mFilterHiFreq->setChecked(flags.getXMAFilterHiFreq());
    mSeek->setChecked(!flags.getXMADisableSeeking());
    mInterleave->setChecked(!flags.getDontInterleave());
    mOptimizeSampleRate->setChecked(flags.getOptimizeSampleRate());
    mEmbedFileNames->setChecked(!flags.getFSB5DontEmbedFileNames());
}

}