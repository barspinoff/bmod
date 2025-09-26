#include "linegraphcontrol.h"

//////////////////////////////////////////////////////////////////////////////
// LineGraphControl
//////////////////////////////////////////////////////////////////////////////
LineGraphControl::LineGraphControl(LineGraph *lineGraph, CPUHistory *cpuHistory, ChannelHistory *channelHistory, CodecHistory *codecHistory, QWidget *parent, Qt::WindowFlags flags)
    : QDialog(parent, flags | Qt::Tool)
{
    mLineGraph                  = lineGraph;
    mCPUHistory                 = cpuHistory;
    mChannelHistory             = channelHistory;
    mCodecHistory               = codecHistory;

    mCPUGroup                   = mLineGraph->addGroup("CPU", "%", 2);
    mCPUDSPLegendItem           = createLineAndLegendItem(mCPUGroup, "DSP", "red");
    mCPUStreamLegendItem        = createLineAndLegendItem(mCPUGroup, "Stream", "green");
    mCPUGeometryLegendItem      = createLineAndLegendItem(mCPUGroup, "Geometry", "yellow");
    mCPUUpdateLegendItem        = createLineAndLegendItem(mCPUGroup, "Update", "blue");
    mCPUTotalLegendItem         = createLineAndLegendItem(mCPUGroup, "Total", "orange");
    mCPUMaxSpinBoxLabel         = new QLabel();
    mCPUMaxSpinBox              = new QSpinBox();
    mCPUMaxLayout               = new QHBoxLayout();
    mCPUDataPageLayout          = new QVBoxLayout();
    mCPUDataPage                = new QWidget();

    mChannelGroup               = mLineGraph->addGroup("Channel", " channel(s)", 0);
    mChannelHardwareLegendItem  = createLineAndLegendItem(mChannelGroup, "Hardware", "cornflowerblue");
    mChannelSoftwareLegendItem  = createLineAndLegendItem(mChannelGroup, "Software", "plum");
    mChannelRealLegendItem      = createLineAndLegendItem(mChannelGroup, "Real", "indianred");
    mChannelVirtualLegendItem   = createLineAndLegendItem(mChannelGroup, "Virtual", "khaki");
    mChannelPlayingLegendItem   = createLineAndLegendItem(mChannelGroup, "Playing", "linen");
    mChannelMaxSpinBoxLabel     = new QLabel();
    mChannelMaxSpinBox          = new QSpinBox();
    mChannelMaxLayout           = new QHBoxLayout();
    mChannelDataPageLayout      = new QVBoxLayout();
    mChannelDataPage            = new QWidget();

    mCodecGroup                 = mLineGraph->addGroup("Codec", " codec(s)", 0);
    mCodecMPEGLegendItem        = createLineAndLegendItem(mCodecGroup, "MPEG", "yellowgreen");
    mCodecADPCMLegendItem       = createLineAndLegendItem(mCodecGroup, "ADPCM", "peru");
    mCodecXMALegendItem         = createLineAndLegendItem(mCodecGroup, "XMA", "seashell");
    mCodecPCMLegendItem         = createLineAndLegendItem(mCodecGroup, "PCM", "tomato");
    mCodecMaxSpinBoxLabel       = new QLabel();
    mCodecMaxSpinBox            = new QSpinBox();
    mCodecMaxLayout             = new QHBoxLayout();
    mCodecDataPageLayout        = new QVBoxLayout();
    mCodecDataPage              = new QWidget(); 

    mDataTypeTab                = new QTabWidget();
    mDoneButton                 = new QPushButton();
    mDoneLayout                 = new QHBoxLayout(); 
    mDialogLayout               = new QVBoxLayout();

    connect(mCPUHistory,         SIGNAL(historyUpdated(int)),  this,  SLOT(slotProcessCPUHistory(int))      );
    connect(mChannelHistory,     SIGNAL(historyUpdated(int)),  this,  SLOT(slotProcessChannelHistory(int))  );
    connect(mCodecHistory,       SIGNAL(historyUpdated(int)),  this,  SLOT(slotProcessCodecHistory(int))    );
    connect(mCPUMaxSpinBox,      SIGNAL(valueChanged(int)),    this,  SLOT(slotMaxSpinBoxChanged(int))      );
    connect(mChannelMaxSpinBox,  SIGNAL(valueChanged(int)),    this,  SLOT(slotMaxSpinBoxChanged(int))      );
    connect(mCodecMaxSpinBox,    SIGNAL(valueChanged(int)),    this,  SLOT(slotMaxSpinBoxChanged(int))      );
    connect(mDoneButton,         SIGNAL(clicked()),            this,  SLOT(accept())                        );
   
    mCPUMaxSpinBoxLabel->setText("Maximum:");

    mCPUMaxSpinBox->setSpecialValueText("Auto");
    mCPUMaxSpinBox->setAccelerated(true);
    mCPUMaxSpinBox->setWrapping(true);
    mCPUMaxSpinBox->setMaximum(100);
    mCPUMaxSpinBox->setSuffix(mCPUGroup->getDisplayUnit());

    mCPUMaxLayout->addStretch();
    mCPUMaxLayout->addWidget(mCPUMaxSpinBoxLabel);
    mCPUMaxLayout->addWidget(mCPUMaxSpinBox);

    mCPUDataPageLayout->addWidget(mCPUDSPLegendItem);
    mCPUDataPageLayout->addWidget(mCPUStreamLegendItem);
    mCPUDataPageLayout->addWidget(mCPUGeometryLegendItem);
    mCPUDataPageLayout->addWidget(mCPUUpdateLegendItem);
    mCPUDataPageLayout->addWidget(mCPUTotalLegendItem);
    mCPUDataPageLayout->addStretch();
    mCPUDataPageLayout->addLayout(mCPUMaxLayout);
    mCPUDataPageLayout->setContentsMargins(10, 10, 10, 10);

    mCPUDataPage->setLayout(mCPUDataPageLayout);

    mChannelMaxSpinBoxLabel->setText("Maximum:");

    mChannelMaxSpinBox->setSpecialValueText("Auto");
    mChannelMaxSpinBox->setAccelerated(true);
    mChannelMaxSpinBox->setWrapping(true);
    mChannelMaxSpinBox->setMaximum(100); // This will be updated as data comes in
    mChannelMaxSpinBox->setSuffix(mChannelGroup->getDisplayUnit());

    mChannelMaxLayout->addStretch();
    mChannelMaxLayout->addWidget(mChannelMaxSpinBoxLabel);
    mChannelMaxLayout->addWidget(mChannelMaxSpinBox);

    mChannelDataPageLayout->addWidget(mChannelHardwareLegendItem);
    mChannelDataPageLayout->addWidget(mChannelSoftwareLegendItem);
    mChannelDataPageLayout->addWidget(mChannelRealLegendItem);
    mChannelDataPageLayout->addWidget(mChannelVirtualLegendItem);
    mChannelDataPageLayout->addWidget(mChannelPlayingLegendItem);
    mChannelDataPageLayout->addStretch();
    mChannelDataPageLayout->addLayout(mChannelMaxLayout);
    mChannelDataPageLayout->setContentsMargins(10, 10, 10, 10);

    mChannelDataPage->setLayout(mChannelDataPageLayout);

    mCodecMaxSpinBoxLabel->setText("Maximum:");

    mCodecMaxSpinBox->setSpecialValueText("Auto");
    mCodecMaxSpinBox->setAccelerated(true);
    mCodecMaxSpinBox->setWrapping(true);
    mCodecMaxSpinBox->setMaximum(100); // This will be updated as data comes in
    mCodecMaxSpinBox->setSuffix(mCodecGroup->getDisplayUnit());

    mCodecMaxLayout->addStretch();
    mCodecMaxLayout->addWidget(mCodecMaxSpinBoxLabel);
    mCodecMaxLayout->addWidget(mCodecMaxSpinBox);

    mCodecDataPageLayout->addWidget(mCodecMPEGLegendItem);
    mCodecDataPageLayout->addWidget(mCodecADPCMLegendItem);
    mCodecDataPageLayout->addWidget(mCodecXMALegendItem);
    mCodecDataPageLayout->addWidget(mCodecPCMLegendItem);
    mCodecDataPageLayout->addStretch();
    mCodecDataPageLayout->addLayout(mCodecMaxLayout);
    mCodecDataPageLayout->setContentsMargins(10, 10, 10, 10);

    mCodecDataPage->setLayout(mCodecDataPageLayout);

    mDataTypeTab->addTab(mCPUDataPage, "CPU");
    mDataTypeTab->addTab(mChannelDataPage, "Channel");
    mDataTypeTab->addTab(mCodecDataPage, "Codec");
    
    mDoneButton->setText("Done");

    mDoneLayout->addStretch();
    mDoneLayout->addWidget(mDoneButton);

    mDialogLayout->addWidget(mDataTypeTab);
    mDialogLayout->addLayout(mDoneLayout);
    mDialogLayout->setContentsMargins(15, 15, 15, 15);
    mDialogLayout->setSpacing(4);

    mSpinboxGroupMap.insert(mCPUMaxSpinBox, mCPUGroup);
    mSpinboxGroupMap.insert(mChannelMaxSpinBox, mChannelGroup);
    mSpinboxGroupMap.insert(mCodecMaxSpinBox, mCodecGroup);

    this->setWindowTitle("Graph Control");
    this->setLayout(mDialogLayout);
}

LineGraphControl::~LineGraphControl()
{

}

LineGraphLegendItem* LineGraphControl::createLineAndLegendItem(LineValuesGroup *group, QString name, QColor color)
{
    LineValues           *line        = group->addLine(name, color);
    LineGraphLegendItem  *legendItem  = new LineGraphLegendItem();

    legendItem->setChecked(false);
    legendItem->setChipColor(color);
    legendItem->setText(name);
    legendItem->setValue(0);
    legendItem->setDisplayUnit(group->getDisplayUnit());
    legendItem->setDisplayPrecision(group->getDisplayPrecision());

    mLegendLineMap.insert(legendItem, line);
    connect(legendItem, SIGNAL(checkedStatusChanged(bool)), this, SLOT(slotLegendItemClicked(bool)));

    return legendItem;
}

void LineGraphControl::showEvent(QShowEvent *evt)
{
    if (mLastPosition != QPoint(0, 0))
    {
        this->move(mLastPosition);
    }
}

void LineGraphControl::hideEvent(QHideEvent *evt)
{
    mLastPosition = this->pos();
}

void LineGraphControl::slotLegendItemClicked(bool checked)
{
    mLegendLineMap.value((LineGraphLegendItem*)sender())->setActive(checked);
}

void LineGraphControl::slotMaxSpinBoxChanged(int maximum)
{
    LineValuesGroup *group = mSpinboxGroupMap.value((QSpinBox*)sender());

    if (maximum == 0)  // Special "Auto" case
    {
        group->setMaximumSliding(true);
    }
    else
    {
        group->setMaximumSliding(false);
        group->setMaximum(maximum);
    }
}

void LineGraphControl::slotProcessCPUHistory(int numNewSnapshots)
{   
    QList<CPUUsageSnapshot> *usageList = mCPUHistory->getHistoryList();
       
    for (int i = usageList->count() - numNewSnapshots; i < usageList->count(); i++)
    {
        mLegendLineMap.value(mCPUDSPLegendItem)->addValue(usageList->at(i).dsp);
        mLegendLineMap.value(mCPUStreamLegendItem)->addValue(usageList->at(i).stream);
        mLegendLineMap.value(mCPUGeometryLegendItem)->addValue(usageList->at(i).geometry);
        mLegendLineMap.value(mCPUUpdateLegendItem)->addValue(usageList->at(i).update);
        mLegendLineMap.value(mCPUTotalLegendItem)->addValue(usageList->at(i).total);
    }

    mCPUDSPLegendItem->setValue(usageList->last().dsp);
    mCPUDSPLegendItem->setMaximumValue(100);
    mCPUStreamLegendItem->setValue(usageList->last().stream);
    mCPUStreamLegendItem->setMaximumValue(100);
    mCPUGeometryLegendItem->setValue(usageList->last().geometry);
    mCPUGeometryLegendItem->setMaximumValue(100);
    mCPUUpdateLegendItem->setValue(usageList->last().update);
    mCPUUpdateLegendItem->setMaximumValue(100);
    mCPUTotalLegendItem->setValue(usageList->last().total);
    mCPUTotalLegendItem->setMaximumValue(100);
    
    mCPUMaxSpinBox->setMaximum(100);
}

void LineGraphControl::slotProcessChannelHistory(int numNewSnapshots)
{   
    QList<ChannelUsageSnapshot> *usageList = mChannelHistory->getHistoryList();

    for (int i = usageList->count() - numNewSnapshots; i < usageList->count(); i++)
    {
        mLegendLineMap.value(mChannelHardwareLegendItem)->addValue(usageList->at(i).hardware);
        mLegendLineMap.value(mChannelSoftwareLegendItem)->addValue(usageList->at(i).software);
        mLegendLineMap.value(mChannelRealLegendItem)->addValue(usageList->at(i).real);
        mLegendLineMap.value(mChannelVirtualLegendItem)->addValue(usageList->at(i).emulated);
        mLegendLineMap.value(mChannelPlayingLegendItem)->addValue(usageList->at(i).playing);
    }

    mChannelHardwareLegendItem->setValue(usageList->last().hardware);
    mChannelHardwareLegendItem->setMaximumValue(usageList->last().hardwareTotal);
    mChannelSoftwareLegendItem->setValue(usageList->last().software);
    mChannelSoftwareLegendItem->setMaximumValue(usageList->last().softwareTotal);
    mChannelRealLegendItem->setValue(usageList->last().real);
    mChannelRealLegendItem->setMaximumValue(usageList->last().realTotal);
    mChannelVirtualLegendItem->setValue(usageList->last().emulated);
    mChannelVirtualLegendItem->setMaximumValue(usageList->last().emulatedTotal);
    mChannelPlayingLegendItem->setValue(usageList->last().playing);
    mChannelPlayingLegendItem->setMaximumValue(usageList->last().playingTotal);

    mChannelMaxSpinBox->setMaximum(mChannelHistory->getMaximumValue());
}

void LineGraphControl::slotProcessCodecHistory(int numNewSnapshots)
{   
    QList<CodecUsageSnapshot> *usageList = mCodecHistory->getHistoryList();

    for (int i = usageList->count() - numNewSnapshots; i < usageList->count(); i++)
    {
        mLegendLineMap.value(mCodecMPEGLegendItem)->addValue(usageList->at(i).mpeg);
        mLegendLineMap.value(mCodecADPCMLegendItem)->addValue(usageList->at(i).adpcm);
        mLegendLineMap.value(mCodecXMALegendItem)->addValue(usageList->at(i).xma);
        mLegendLineMap.value(mCodecPCMLegendItem)->addValue(usageList->at(i).raw);
    }

    mCodecMPEGLegendItem->setValue(usageList->last().mpeg);
    mCodecMPEGLegendItem->setMaximumValue(usageList->last().mpegTotal);
    mCodecADPCMLegendItem->setValue(usageList->last().adpcm);
    mCodecADPCMLegendItem->setMaximumValue(usageList->last().adpcmTotal);
    mCodecXMALegendItem->setValue(usageList->last().xma);
    mCodecXMALegendItem->setMaximumValue(usageList->last().xmaTotal);
    mCodecPCMLegendItem->setValue(usageList->last().raw);
    mCodecPCMLegendItem->setMaximumValue(usageList->last().rawTotal);

    mCodecMaxSpinBox->setMaximum(mCodecHistory->getMaximumValue());
}


//////////////////////////////////////////////////////////////////////////////
// LineGraphLegendItem
//////////////////////////////////////////////////////////////////////////////
LineGraphLegendItem::LineGraphLegendItem(QWidget *parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    mValue              = 0;
    mMaximumValue       = 0;
    mDisplayUnit        = "";
    mDisplayPrecision   = 0;

    mActiveCheckBox     = new QCheckBox();
    mValueLabel         = new ProfilerSimpleLabel();
    mColorChipFrame     = new QFrame();
    mWidgetLayout       = new QHBoxLayout();

    connect(mActiveCheckBox, SIGNAL(stateChanged(int)), this, SLOT(slotActiveCheckBoxStatusChanged(int)));

    mColorChipFrame->setFrameStyle(QFrame::Box | QFrame::Plain);
    mColorChipFrame->setMinimumSize(ICON_SIZE, ICON_SIZE);
    mColorChipFrame->setMaximumSize(ICON_SIZE, ICON_SIZE);
    mColorChipFrame->setAutoFillBackground(true);

    mWidgetLayout->setContentsMargins(0, 0, 0, 0);
    mWidgetLayout->setSpacing(15);
    mWidgetLayout->addWidget(mActiveCheckBox);
    mWidgetLayout->addStretch();
    mWidgetLayout->addWidget(mValueLabel);
    mWidgetLayout->addWidget(mColorChipFrame);

    this->setLayout(mWidgetLayout);
}

LineGraphLegendItem::~LineGraphLegendItem()
{

}

bool LineGraphLegendItem::getChecked()
{
    return mActiveCheckBox->isChecked();
}

void LineGraphLegendItem::setChecked(bool checked)
{
    if (mActiveCheckBox->isChecked() != checked)
    {
        mActiveCheckBox->setChecked(checked);
        emit checkedStatusChanged(checked);
    }
}

QColor LineGraphLegendItem::getChipColor()
{
    return mColorChipFrame->palette().window().color();
}

void LineGraphLegendItem::setChipColor(QColor color)
{
    QPalette backPalette;

    backPalette.setBrush(QPalette::Window, color);
    mColorChipFrame->setPalette(backPalette);
}

QString LineGraphLegendItem::getText()
{
    return mActiveCheckBox->text();
}

void LineGraphLegendItem::setText(QString text)
{
    mActiveCheckBox->setText(text);
}

float LineGraphLegendItem::getValue()
{
    return mValue;
}

void LineGraphLegendItem::setValue(float value)
{
    mValue = value;

    updateValue();
}

QString LineGraphLegendItem::getDisplayUnit()
{
    return mDisplayUnit;
}

void LineGraphLegendItem::setDisplayUnit(QString displayUnit)
{
    mDisplayUnit = displayUnit;
    
    updateValue();
}

int LineGraphLegendItem::getDisplayPrecision()
{
    return mDisplayPrecision;
}

void LineGraphLegendItem::setDisplayPrecision(int displayPrecision)
{
    mDisplayPrecision = displayPrecision;
    
    updateValue();
}

float LineGraphLegendItem::getMaximumValue()
{
    return mMaximumValue;
}

void LineGraphLegendItem::setMaximumValue(float value)
{
    mMaximumValue = value;
    
    updateValue();
}

void LineGraphLegendItem::slotActiveCheckBoxStatusChanged(int state)
{
    emit checkedStatusChanged(mActiveCheckBox->isChecked());
}

void LineGraphLegendItem::updateValue()
{
    mValueLabel->setText(QString("%1 / %2%3").arg(mValue, 0, 'f', mDisplayPrecision).arg(mMaximumValue, 0, 'f', mDisplayPrecision).arg(mDisplayUnit));
}
