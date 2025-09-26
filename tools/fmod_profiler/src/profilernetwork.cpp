#include "profilernetwork.h"

ProfilerNetwork::ProfilerNetwork()
{
    mPacketList     = new QList<QByteArray>();
    mReconnect      = false;
    mConnecting     = false;
    mLastAddress    = "127.0.0.1";

    mNetworkSocket  = new QTcpSocket();
    connect(mNetworkSocket, SIGNAL(connected()), this, SLOT(slotSocketConnected()));
    connect(mNetworkSocket, SIGNAL(readyRead()), this, SLOT(slotPacketArrived()));
    connect(mNetworkSocket, SIGNAL(error(QAbstractSocket::SocketError)), this, SLOT(slotSocketErrorOccurred(QAbstractSocket::SocketError)));

    mReconnectTimer = new QTimer();
    mReconnectTimer->setInterval(NET_RECONNECT_WAIT);
    connect(mReconnectTimer, SIGNAL(timeout()), this, SLOT(slotReconnectTimeout()));

    mIdleTimer = new QTimer();
    mIdleTimer->setInterval(NET_IDLE_TIMEOUT);
    mIdleTimer->setSingleShot(true);
    connect(mIdleTimer, SIGNAL(timeout()), this, SLOT(slotIdleTimeout()));
}


ProfilerNetwork::~ProfilerNetwork()
{
    if (mNetworkSocket)
    {
        delete(mNetworkSocket);
        mNetworkSocket = NULL;
    }
}


void ProfilerNetwork::setState(ProfilerNetworkState state)
{    
    switch (state)
    {
        case PROFILERNET_DISCONNECTED :
        {
            mConnecting = false;
            setAutoReconnect(false);
            mIdleTimer->stop();
                        
            emit statusChanged("Disconnected.");
            break;
        }
        case PROFILERNET_CONNECTING :
        {
            mConnecting = true;
            
            if (!mReconnect)
            {
                emit statusChanged("Attempting to connect...");
            }
            break;
        }
        case PROFILERNET_CONNECTED :
        {
            mConnecting = false;
            setAutoReconnect(false);
                        
            emit statusChanged("Connected.");
            break;
        }
        case PROFILERNET_ERR_CONNECT_FAILED :
        {
            mConnecting = false;
            
            if (!mReconnect)
            {
                emit statusChanged("Connection failed... Disconnected.");
            }
            break;
        }
        case PROFILERNET_ERR_SOCKET :
        {
            mConnecting = false;
            setAutoReconnect(false);
            mIdleTimer->stop();
            
            emit statusChanged("A socket error has occurred... Disconnected.");
            break;
        }
        case PROFILERNET_ERR_TARGET_CLOSED :
        {
            mConnecting = false;
            setAutoReconnect(true);
            mIdleTimer->stop();
            
            emit statusChanged("Target closed... Attempting reconnection.");
            break;
        }
    }
}

//////////////////////////////////////////////////////////////////////////////
// Public Functions
//////////////////////////////////////////////////////////////////////////////

void ProfilerNetwork::connectToHost(QString address, unsigned short port)
{
    unsigned short portNumber = port ? port : FMOD::FMOD_PROFILE_PORT;

    mLastAddress  = address;
    mLastPort     = portNumber;

    setState(PROFILERNET_CONNECTING);

    // Start a non-blocking connect
    mNetworkSocket->connectToHost(address, portNumber);
}


void ProfilerNetwork::disconnectFromHost()
{      
    // Abort the current connection right now
    mNetworkSocket->abort();
    setState(PROFILERNET_DISCONNECTED);
}


bool ProfilerNetwork::isConnecting()
{
    return (mConnecting || mReconnect);
}


bool ProfilerNetwork::isConnected()
{
    return (mNetworkSocket->state() == QAbstractSocket::ConnectedState);
}


void ProfilerNetwork::requestDataType(unsigned char type, unsigned char subtype, unsigned int updatetime)
{
    FMOD::ProfilePacketControlRequestData requestPacket;

    if (!isConnected())
    {
        return;
    }

    // Request could be a pause so reset idle timer just in case
    mIdleTimer->stop();

    // Prepare a data request packet
    requestPacket.hdr.size       = qToLittleEndian((unsigned int)sizeof(requestPacket));
    requestPacket.hdr.timestamp  = qToLittleEndian(0);
    requestPacket.hdr.type       = FMOD::FMOD_PROFILE_DATATYPE_CONTROL;
    requestPacket.hdr.subtype    = FMOD::FMOD_PROFILE_DATASUBTYPE_CONTROL_REQUESTDATA;
    requestPacket.hdr.version    = FMOD::FMOD_PROFILE_VERSION;
    requestPacket.hdr.flags      = 0;
    requestPacket.type           = type;
    requestPacket.subtype        = subtype;
    requestPacket.updatetime     = qToLittleEndian(updatetime);

    // Send the data request packet
    int bytesWritten = mNetworkSocket->write((const char *)&requestPacket, sizeof(requestPacket));    
    if (bytesWritten != sizeof(requestPacket))
    {
        // Error writing to the socket (error condition)
        mNetworkSocket->abort();
        setState(PROFILERNET_ERR_SOCKET);
        return;
    }
}


int ProfilerNetwork::getNumWaitingPackets(unsigned char type, unsigned char subtype)
{
    FMOD::ProfilePacketHeader *packetHeader = NULL;
    int                        packetCount  = 0;
    
    // Find the total number of packets of the type requested
    for (int i = 0; i < mPacketList->count(); i++)
    {
        packetHeader = (FMOD::ProfilePacketHeader*)mPacketList->at(i).constData();

        if (packetHeader->type == type &&
            packetHeader->subtype == subtype)
        {
            packetCount++;
        }
    }
    
    return packetCount;
}


QByteArray ProfilerNetwork::getPacket(unsigned char type, unsigned char subtype)
{
    FMOD::ProfilePacketHeader *packetHeader = NULL;
    
    // Find the oldest packet of the type requested and return it (removing it from the list)
    for (int i = 0; i < mPacketList->count(); i++)
    {
        packetHeader = (FMOD::ProfilePacketHeader*)mPacketList->at(i).constData();

        if (packetHeader->type == type &&
            packetHeader->subtype == subtype)
        {
            return mPacketList->takeAt(i);
        }
    }
    
    return NULL;
}

//////////////////////////////////////////////////////////////////////////////
// Networking Functions
//////////////////////////////////////////////////////////////////////////////

void ProfilerNetwork::slotSocketConnected()
{
    setState(PROFILERNET_CONNECTED);
}


void ProfilerNetwork::slotSocketErrorOccurred(QAbstractSocket::SocketError socketError)
{
    switch (socketError)
    {
        case QAbstractSocket::ConnectionRefusedError :
        {
            setState(PROFILERNET_ERR_CONNECT_FAILED);
            break;
        }
        case QAbstractSocket::RemoteHostClosedError :
        {
            setState(PROFILERNET_ERR_TARGET_CLOSED);
            break;
        }
        default:
        {
            setState(PROFILERNET_ERR_SOCKET);
            break;
        }
    }
}


void ProfilerNetwork::slotPacketArrived()
{   
    FMOD::ProfilePacketHeader   peekPacketHeader;
    FMOD::ProfilePacketHeader  *realPacketHeader;
    QByteArray                  packet;
    
    mIdleTimer->start();

    // Loop until we have got all waiting bytes
    while (mNetworkSocket->bytesAvailable())
    {    
        // Do we have enough bytes to peek at the header?
        if (mNetworkSocket->bytesAvailable() < sizeof(FMOD::ProfilePacketHeader))
        {
            // Not enough data to read header (normal operation)
            break;
        }

        // Peek at the header
        int byteReturned = 0;
        byteReturned = mNetworkSocket->peek((char*)&peekPacketHeader, sizeof(FMOD::ProfilePacketHeader));
        if (byteReturned != sizeof(FMOD::ProfilePacketHeader))
        {
            // Error peeking at the socket (error condition)
            mNetworkSocket->abort();
            setState(PROFILERNET_ERR_SOCKET);
            return;
        }

        // Endian swap peeked header
        peekPacketHeader.size       = qFromLittleEndian(peekPacketHeader.size);
        peekPacketHeader.timestamp  = qFromLittleEndian(peekPacketHeader.timestamp);
        
        // Do we have enough data to read the entire packet?
        if (mNetworkSocket->bytesAvailable() < peekPacketHeader.size)
        {
            // Not enough data to read payload (normal operation)
            break;
        }
        
        // Read the whole packet now
        packet = mNetworkSocket->read(peekPacketHeader.size);
        if (packet.length() != peekPacketHeader.size)
        {
            // Error reading from the socket (error condition)
            mNetworkSocket->abort();
            setState(PROFILERNET_ERR_SOCKET);
            return;
        }
        
        // Endian swap actual read header
        realPacketHeader             = (FMOD::ProfilePacketHeader*)packet.data();        
        realPacketHeader->size       = qFromLittleEndian(realPacketHeader->size);
        realPacketHeader->timestamp  = qFromLittleEndian(realPacketHeader->timestamp);

        // Add the packet to the packet list
        mPacketList->append(packet);
    }

    if (mPacketList->count())
    {
        emit packetReady();
    }

    return;
}


void ProfilerNetwork::setAutoReconnect(bool reconnect)
{
    if (reconnect)
    {
        mReconnect = true;
        mReconnectTimer->start();
    }
    else
    {
        mReconnect = false;
        mReconnectTimer->stop();
    }
}


void ProfilerNetwork::slotReconnectTimeout()
{
    connectToHost(mLastAddress, mLastPort); 
}


void ProfilerNetwork::slotIdleTimeout()
{   
    // If the target goes not-responding, act as if it closed the connection
    mNetworkSocket->abort();
    setState(PROFILERNET_ERR_TARGET_CLOSED);
}