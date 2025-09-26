#ifndef PROFILERNETWORK_H
#define PROFILERNETWORK_H

#include <QList>
#include <QObject>
#include <QString>
#include <QTcpSocket>
#include <QtEndian>
#include <QTimer>
#include "fmod_profile_pkt.h"

#define NET_RECONNECT_WAIT 5000
#define NET_IDLE_TIMEOUT   3000

class ProfilerNetwork : public QObject
{
    Q_OBJECT

    enum ProfilerNetworkState
    {
        PROFILERNET_DISCONNECTED,
        PROFILERNET_CONNECTING,
        PROFILERNET_CONNECTED,
        PROFILERNET_ERR_CONNECT_FAILED,
        PROFILERNET_ERR_TARGET_CLOSED,
        PROFILERNET_ERR_SOCKET
    };

  private:

    QTcpSocket            *mNetworkSocket;
    QList<QByteArray>     *mPacketList;
    QTimer                *mReconnectTimer;
    QTimer                *mIdleTimer;
    bool                   mConnecting;
    bool                   mReconnect;
    QString                mLastAddress;
    unsigned short         mLastPort;

    void setState(ProfilerNetworkState state);
    void setAutoReconnect(bool reconnect);

  public:

    ProfilerNetwork();
    ~ProfilerNetwork();

    void connectToHost(QString address, unsigned short port);
    void disconnectFromHost();
    void requestDataType(unsigned char type, unsigned char subtype, unsigned int updatetime);
    bool isConnecting();
    bool isConnected();
    QByteArray getPacket(unsigned char type, unsigned char subType);
    int getNumWaitingPackets(unsigned char type, unsigned char subType);

  private slots:
  
    void slotSocketConnected();
    void slotSocketErrorOccurred(QAbstractSocket::SocketError socketError);
    void slotPacketArrived();
    void slotReconnectTimeout();
    void slotIdleTimeout();

  signals:

    void statusChanged(QString status);
    void packetReady();
};

#endif // PROFILERNETWORK_H