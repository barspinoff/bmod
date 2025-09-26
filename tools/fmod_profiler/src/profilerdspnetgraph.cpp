#include "profilerdspnetgraph.h"

ProfilerDSPNetGraph::ProfilerDSPNetGraph(DSPNetTree *dspNetTree, QWidget *parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    QPalette backPalette;

    mDSPNetTree                 = dspNetTree;
    mDSPNetGraph                = new DSPNetGraph(dspNetTree);
    mCornerWidget               = new QWidget();
    mGraphScrollArea            = new QScrollArea();
    mShowExcessiveCheckBox      = new QCheckBox();
    mShowInactiveCheckBox       = new QCheckBox();
	mShowCPUUsageCheckBox       = new QCheckBox();
    mShowVolumeLevelsCheckBox   = new QCheckBox();
    mShowLayout                 = new QHBoxLayout();
    mShowGroupBox               = new QGroupBox();
    mMinCPULabel                = new QLabel();
    mMinCPUSpinBox              = new QSpinBox();
    mMaxCPULabel                = new QLabel();
    mMaxCPUSpinBox              = new QSpinBox();
    mInclusiveCPUCheckBox       = new QCheckBox();
    mCPUUsageLayout             = new QHBoxLayout();
    mCPUUsageGroupBox           = new QGroupBox;
    mSaveImageButton            = new QPushButton();
    mControlLayout              = new QHBoxLayout();
    mWidgetLayout               = new QVBoxLayout();

    connect(mShowExcessiveCheckBox,     SIGNAL(stateChanged(int)),  this,  SLOT(slotShowExcessiveStateChanged(int))     );
    connect(mShowInactiveCheckBox,      SIGNAL(stateChanged(int)),  this,  SLOT(slotShowInactiveStateChanged(int))      );
	connect(mShowCPUUsageCheckBox,      SIGNAL(stateChanged(int)),  this,  SLOT(slotShowCPUUsageStateChanged(int))      );
    connect(mShowVolumeLevelsCheckBox,  SIGNAL(stateChanged(int)),  this,  SLOT(slotShowVolumeLevelsStateChanged(int))  );
    connect(mMinCPUSpinBox,             SIGNAL(valueChanged(int)),  this,  SLOT(slotMinCPUValueChanged(int))            );
    connect(mMaxCPUSpinBox,             SIGNAL(valueChanged(int)),  this,  SLOT(slotMaxCPUValueChanged(int))            );
    connect(mInclusiveCPUCheckBox,      SIGNAL(stateChanged(int)),  this,  SLOT(slotInclusiveCPUStateChanged(int))      );
    connect(mSaveImageButton,           SIGNAL(clicked()),          this,  SLOT(slotSaveImage())                        );

    mDSPNetGraph->setCursor(Qt::OpenHandCursor);
    mDSPNetGraph->installEventFilter(this);

    backPalette.setBrush(QPalette::Window, mGraphScrollArea->verticalScrollBar()->palette().button());
    mCornerWidget->setPalette(backPalette);
    mCornerWidget->setAutoFillBackground(true);

    backPalette.setBrush(QPalette::Window, QBrush(QColor(49, 56, 64)));
    mGraphScrollArea->setPalette(backPalette);
    mGraphScrollArea->setAutoFillBackground(true);
    mGraphScrollArea->installEventFilter(this);
    mGraphScrollArea->setFrameStyle(QFrame::Panel | QFrame::Sunken);
    mGraphScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    mGraphScrollArea->setCornerWidget(mCornerWidget);
    mGraphScrollArea->setWidget(mDSPNetGraph);

    mShowExcessiveCheckBox->setText("Excessive Inputs");
    mShowExcessiveCheckBox->setChecked(true);
    
    mShowInactiveCheckBox->setText("Inactive Inputs");
    mShowInactiveCheckBox->setChecked(true);

	mShowCPUUsageCheckBox->setText("CPU Usage");
    mShowCPUUsageCheckBox->setChecked(false);

	mShowVolumeLevelsCheckBox->setText("Volume Levels");
    mShowVolumeLevelsCheckBox->setChecked(false);

    mShowLayout->setContentsMargins(5, 5, 5, 5);
    mShowLayout->addWidget(mShowExcessiveCheckBox);
    mShowLayout->addWidget(mShowInactiveCheckBox);
    mShowLayout->addWidget(mShowCPUUsageCheckBox);
    mShowLayout->addWidget(mShowVolumeLevelsCheckBox);

    mShowGroupBox->setTitle("Show");
    mShowGroupBox->setLayout(mShowLayout);

    mMinCPULabel->setText("Low:");

    mMinCPUSpinBox->setSuffix("%");
    mMinCPUSpinBox->setValue(0);
    mMinCPUSpinBox->setRange(0, 19);
    
    mMaxCPULabel->setText("High:");

    mMaxCPUSpinBox->setSuffix("%");
    mMaxCPUSpinBox->setValue(20);
    mMaxCPUSpinBox->setRange(1, 100);

	mInclusiveCPUCheckBox->setText("Inclusive");
    mInclusiveCPUCheckBox->setChecked(false);

    mCPUUsageLayout->setContentsMargins(5, 5, 5, 5);
    mCPUUsageLayout->addWidget(mMinCPULabel);
    mCPUUsageLayout->addWidget(mMinCPUSpinBox);
    mCPUUsageLayout->addWidget(mMaxCPULabel);
    mCPUUsageLayout->addWidget(mMaxCPUSpinBox);
    mCPUUsageLayout->addWidget(mInclusiveCPUCheckBox);

    mCPUUsageGroupBox->setTitle("CPU Usage");
    mCPUUsageGroupBox->setLayout(mCPUUsageLayout);
    mCPUUsageGroupBox->setEnabled(false);

    mSaveImageButton->setText("Screen Capture");

    mControlLayout->addWidget(mShowGroupBox);
    mControlLayout->addWidget(mCPUUsageGroupBox);
    mControlLayout->addStretch();
    mControlLayout->addWidget(mSaveImageButton);
    mControlLayout->setSpacing(6);
    
    mWidgetLayout->setContentsMargins(0, 0, 0, 0);
    mWidgetLayout->addWidget(mGraphScrollArea);
    mWidgetLayout->addLayout(mControlLayout);
    mWidgetLayout->setSpacing(4);

    this->setLayout(mWidgetLayout);
}


ProfilerDSPNetGraph::~ProfilerDSPNetGraph()
{

}


bool ProfilerDSPNetGraph::eventFilter(QObject *obj, QEvent *e)
{
    if (e->type() == QEvent::Wheel)
    {
        QWheelEvent  *wheelEvent  = static_cast<QWheelEvent *>(e);
        int           numDegrees  = wheelEvent->delta() / 8;
        int           numSteps    = numDegrees / 15;
        float         scale       = 0;

        // Only adjust the scale for vertical scrolls
        if (wheelEvent->orientation() == Qt::Vertical)
        {
            scale = mDSPNetGraph->getScale();
            
            // One 'step' should be one click of a mouse wheel roll
            scale += (numSteps / 10.0f);

            mDSPNetGraph->setScale(scale);
        }

        // Eat the event
        return true;
    }
    else
    {
        // Handle the event as usual
        return QObject::eventFilter(obj, e);
    }
}


void ProfilerDSPNetGraph::mousePressEvent(QMouseEvent *e)
{
    mLastMousePressPoint = e->pos();
    mDSPNetGraph->setCursor(Qt::ClosedHandCursor);
}


void ProfilerDSPNetGraph::mouseReleaseEvent(QMouseEvent *e)
{
    mDSPNetGraph->setCursor(Qt::OpenHandCursor);
}


void ProfilerDSPNetGraph::mouseMoveEvent(QMouseEvent *e)
{
    int xPos = 0;
    int yPos = 0;
    
    QPoint moveDistance = (mLastMousePressPoint - e->pos()) * 2;    // *2 for a speed up
    mLastMousePressPoint = e->pos();

    xPos = mGraphScrollArea->horizontalScrollBar()->value();
    yPos = mGraphScrollArea->verticalScrollBar()->value();
    
    mGraphScrollArea->horizontalScrollBar()->setValue(xPos + moveDistance.x());
    mGraphScrollArea->verticalScrollBar()->setValue(yPos + moveDistance.y());
}


void ProfilerDSPNetGraph::slotShowExcessiveStateChanged(int state)
{
    if (state == Qt::Unchecked)
    {
        mDSPNetGraph->setShowExcessiveInputs(false);
    }
    else if (state == Qt::Checked)
    {
        mDSPNetGraph->setShowExcessiveInputs(true);
    }
}


void ProfilerDSPNetGraph::slotShowInactiveStateChanged(int state)
{
    if (state == Qt::Unchecked)
    {
        mDSPNetGraph->setShowInactiveInputs(false);
    }
    else if (state == Qt::Checked)
    {
        mDSPNetGraph->setShowInactiveInputs(true);
    }
}


void ProfilerDSPNetGraph::slotShowCPUUsageStateChanged(int state)
{
    if (state == Qt::Unchecked)
    {
        mDSPNetGraph->setShowCPUUsage(false);
        mCPUUsageGroupBox->setEnabled(false);
    }
    else if (state == Qt::Checked)
    {
        mDSPNetGraph->setShowCPUUsage(true);
        mCPUUsageGroupBox->setEnabled(true);
    }
}


void ProfilerDSPNetGraph::slotShowVolumeLevelsStateChanged(int state)
{
    if (state == Qt::Unchecked)
    {
        mDSPNetGraph->setShowVolumeLevels(false);
    }
    else if (state == Qt::Checked)
    {
        mDSPNetGraph->setShowVolumeLevels(true);
    }
}


void ProfilerDSPNetGraph::slotMinCPUValueChanged(int value)
{
    mMaxCPUSpinBox->setRange(value + 1, 100);
    mDSPNetGraph->setMinCPUUsage(value / 100.0f);
}


void ProfilerDSPNetGraph::slotMaxCPUValueChanged(int value)
{
    mMinCPUSpinBox->setRange(0, value - 1);
    mDSPNetGraph->setMaxCPUUsage(value / 100.0f);
}


void ProfilerDSPNetGraph::slotInclusiveCPUStateChanged(int state)
{
    if (state == Qt::Unchecked)
    {
        mDSPNetGraph->setInclusiveCPUUsage(false);
    }
    else if (state == Qt::Checked)
    {
        mDSPNetGraph->setInclusiveCPUUsage(true);
    }
}

void ProfilerDSPNetGraph::slotSaveImage()
{
    QString fileName = QFileDialog::getSaveFileName(this, "Save Image", QDir::homePath() + "/dspnet_capture.png", "Image Files (*.png *.jpg *.bmp)");

    if (!fileName.isNull())
    {
        float scale = 0.0;
        
        scale = mDSPNetGraph->getScale();
        mDSPNetGraph->setScale(1.0f);

        mDSPNetGraph->saveTree(fileName);

        mDSPNetGraph->setScale(scale);
    }
}