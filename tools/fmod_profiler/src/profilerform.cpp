#include "profilerform.h"

ProfilerForm::ProfilerForm(QWidget* parent, Qt::WindowFlags flags)
    : QWidget(parent, flags)
{
    QPalette backPalette;

    mProfilerNetwork     = new ProfilerNetwork();
    mDSPNetTree          = new DSPNetTree(mProfilerNetwork);
    mCPUHistory          = new CPUHistory(mProfilerNetwork);
    mChannelHistory      = new ChannelHistory(mProfilerNetwork);
    mCodecHistory        = new CodecHistory(mProfilerNetwork);

    mConnecting          = false;
    mConnected           = false;
    mPaused              = false;

    mStatusTextLabel     = new QLabel();
    mStatusLabel         = new QLabel();
    mIpAddressTextLabel  = new QLabel();
    mIpAddressText       = new QLineEdit();
    mPortTextLabel       = new QLabel();
    mPortText            = new QLineEdit();
    mConnectButton       = new QPushButton();
    mPauseButton         = new QPushButton();
    mTopControlLayout    = new QHBoxLayout();
    mDSPNetGraph         = new ProfilerDSPNetGraph(mDSPNetTree);
    mGraphSplitter       = new QSplitter();
    mLineGraph           = new ProfilerLineGraph(mCPUHistory, mChannelHistory, mCodecHistory);
    mFormLayout          = new QVBoxLayout();

    connect(mProfilerNetwork,  SIGNAL(statusChanged(QString)),  this,  SLOT(slotStatusChanged(QString)));
    connect(mDSPNetTree,       SIGNAL(statusChanged(QString)),  this,  SLOT(slotStatusChanged(QString)));
    connect(mCPUHistory,       SIGNAL(statusChanged(QString)),  this,  SLOT(slotStatusChanged(QString)));
    connect(mChannelHistory,   SIGNAL(statusChanged(QString)),  this,  SLOT(slotStatusChanged(QString)));
    connect(mCodecHistory,     SIGNAL(statusChanged(QString)),  this,  SLOT(slotStatusChanged(QString)));
    connect(mConnectButton,    SIGNAL(clicked()),               this,  SLOT(slotConnect())             );
    connect(mPauseButton,      SIGNAL(clicked()),               this,  SLOT(slotPause())               );
    
    mStatusTextLabel->setText("Status:");
    
    mStatusLabel->setText("Disconnected.");
    
    mIpAddressTextLabel->setText("IP:");
    
    mIpAddressText->setInputMask("000.000.000.000;_");
    mIpAddressText->setAlignment(Qt::AlignHCenter);
    mIpAddressText->setText("127.0.0.1");
    mIpAddressText->setMaximumWidth(mIpAddressText->fontMetrics().width("  000.000.000.000  "));
    mIpAddressText->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);

    mPortTextLabel->setText("Port:");
    
    mPortText->setInputMask("00000;_");
    mPortText->setAlignment(Qt::AlignHCenter);
    mPortText->setText(QString("%1").arg(FMOD::FMOD_PROFILE_PORT));
    mPortText->setMaximumWidth(mIpAddressText->fontMetrics().width("  00000  "));
    mPortText->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    
    mConnectButton->setText("Connect");
    
    mPauseButton->setText("Pause");
    mPauseButton->setEnabled(false);

    mTopControlLayout->setContentsMargins(2, 2, 2, 2);    
    mTopControlLayout->addWidget(mStatusTextLabel);
    mTopControlLayout->addWidget(mStatusLabel);
    mTopControlLayout->addStretch();
    mTopControlLayout->addWidget(mIpAddressTextLabel);
    mTopControlLayout->addWidget(mIpAddressText);
    mTopControlLayout->addWidget(mPortTextLabel);
    mTopControlLayout->addWidget(mPortText);
    mTopControlLayout->addWidget(mConnectButton);
    mTopControlLayout->addWidget(mPauseButton);
    mTopControlLayout->setSpacing(6);

    mDSPNetGraph->layout()->setContentsMargins(0, 0, 0, 6);

    mLineGraph->layout()->setContentsMargins(0, 6, 0, 0);

    mGraphSplitter->setOrientation(Qt::Vertical);
    mGraphSplitter->setChildrenCollapsible(false);
    mGraphSplitter->setOpaqueResize(false);
    mGraphSplitter->setContentsMargins(0, 0, 0, 0);
    mGraphSplitter->addWidget(mDSPNetGraph);
    mGraphSplitter->addWidget(mLineGraph);
        
    mFormLayout->addLayout(mTopControlLayout);
    mFormLayout->addWidget(mGraphSplitter);
    mFormLayout->setSpacing(2);

    this->setLayout(mFormLayout);
    setWindowTitle("Profiler");
}


ProfilerForm::~ProfilerForm()
{
    if (mCodecHistory)
    {
        delete mCodecHistory;
        mCodecHistory = NULL;
    }

    if (mChannelHistory)
    {
        delete mChannelHistory;
        mChannelHistory = NULL;
    }

    if (mCPUHistory)
    {
        delete mCPUHistory;
        mCPUHistory = NULL;
    }

    if (mDSPNetTree)
    {
        delete mDSPNetTree;
        mDSPNetTree = NULL;
    }

    if (mProfilerNetwork)
    {
        delete mProfilerNetwork;
        mProfilerNetwork = NULL;
    }
}


void ProfilerForm::closeEvent(QCloseEvent *e)
{
    emit signalWindowClose();
}


void ProfilerForm::requestData(bool request)
{
    mProfilerNetwork->requestDataType(FMOD::FMOD_PROFILE_DATATYPE_DSP,      FMOD::FMOD_PROFILE_DATASUBTYPE_DSP_NETWORK,     request ? PROFILER_DSPNET_UPDATE_RATE   : 0);
    mProfilerNetwork->requestDataType(FMOD::FMOD_PROFILE_DATATYPE_CPU,      FMOD::FMOD_PROFILE_DATASUBTYPE_CPU_TOTALS,      request ? PROFILER_GRAPH_UPDATE_RATE    : 0);
    mProfilerNetwork->requestDataType(FMOD::FMOD_PROFILE_DATATYPE_CHANNEL,  FMOD::FMOD_PROFILE_DATASUBTYPE_CHANNEL_TOTALS,  request ? PROFILER_GRAPH_UPDATE_RATE    : 0);
    mProfilerNetwork->requestDataType(FMOD::FMOD_PROFILE_DATATYPE_CODEC,    FMOD::FMOD_PROFILE_DATASUBTYPE_CODEC_TOTALS,    request ? PROFILER_GRAPH_UPDATE_RATE    : 0);
}


void ProfilerForm::slotConnect()
{     
    if (mProfilerNetwork->isConnected() || mProfilerNetwork->isConnecting())
    {
        mProfilerNetwork->disconnectFromHost();
    }
    else
    {
        mProfilerNetwork->connectToHost(mIpAddressText->text(), mPortText->text().toUShort());
    }
}


void ProfilerForm::slotPause()
{
    mPaused = !mPaused;
    mPauseButton->setText(mPaused ? "Resume" : "Pause");
    requestData(!mPaused);
}


void ProfilerForm::slotStatusChanged(QString status)
{
    bool wasConnected   = mConnected;
    bool wasConnecting  = mConnecting; 
    
    mStatusLabel->setText(status);
    
    // Just started connecting
    if (!wasConnecting && mProfilerNetwork->isConnecting())
    {
        mConnected   = false;
        mConnecting  = true;
        mPaused      = false;

        mIpAddressText->setEnabled(false);
        mPortText->setEnabled(false);
        mConnectButton->setText("Disconnect");
        mPauseButton->setEnabled(false);
        mPauseButton->setText("Pause");
    }
    // Just connected
    if (!wasConnected && mProfilerNetwork->isConnected())
    {       
        mConnected   = true;
        mConnecting  = false;
        mPaused      = false;

        mIpAddressText->setEnabled(false);
        mPortText->setEnabled(false);
        mConnectButton->setText("Disconnect");
        mPauseButton->setEnabled(true);
        mPauseButton->setText("Pause");        
        
        requestData(true);
    }
    // Just disconnected
    else if (wasConnected && !mProfilerNetwork->isConnected())
    {
        mConnected   = false;
        mConnecting  = false;
        mPaused      = false;
        
        mIpAddressText->setEnabled(true);
        mPortText->setEnabled(true);
        mConnectButton->setText("Connect");
        mPauseButton->setEnabled(false);
        mPauseButton->setText("Pause");
    }
    // Just failed connecting
    else if (wasConnecting && !mProfilerNetwork->isConnecting() && !mProfilerNetwork->isConnected())
    {
        mConnected   = false;
        mConnecting  = false;
        mPaused      = false;
        
        mIpAddressText->setEnabled(true);
        mPortText->setEnabled(true);
        mConnectButton->setText("Connect");
        mPauseButton->setEnabled(false);
        mPauseButton->setText("Pause");

        QMessageBox msgBox;
        msgBox.setIcon(QMessageBox::Information);
        msgBox.setWindowTitle("Connection Error");
        msgBox.setText("Could not connect to target.");
        msgBox.setInformativeText("<ul><li>Target IP address or port is incorrect.<br />"
                                  "<li>Target is not running or not yet initialized.<br />"
                                  "<li>Target has not enabled profiling with FMOD_INIT_ENABLE_PROFILE in System::init().<br />"
                                  "<li>Target platform is not supported, must be Windows, PS3, Xbox360, Mac, iPhone, Linux or Solaris.</ul>");
        msgBox.exec();
    }
}
