#include "fmod_net.h"
#include "fmod_os_misc.h"
#include "fmod_types.h"

//#include <arpa/inet.h>
#include <fcntl.h>
//#include <netdb.h>
//#include <netinet/in.h>
#include <string.h>
//#include <sys/errno.h>
//#include <sys/socket.h>
#include <sys/types.h>
//#include <unistd.h>
#include <WinSock2.h>

#ifdef FMOD_USE_GETGLOBALS
    #undef FMOD_SUPPORT_NET
#endif

#ifdef FMOD_SUPPORT_NET
 
//#define SOCKET_ERROR -1

static int                       FMOD_OS_Net_Init_Count   = 0;
static FMOD_OS_CRITICALSECTION  *resolve_crit             = NULL;


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Init()
{
    FMOD_RESULT result = FMOD_OK;
	WSAData ws;

    if (FMOD_OS_Net_Init_Count == 0)
    {
		WSAStartup(MAKEWORD(2, 0), &ws);
        result = FMOD_OS_CriticalSection_Create(&resolve_crit);
        if (result != FMOD_OK)
        {
			WSACleanup();
            return result;
        }

        FMOD_OS_Net_Init_Count++;
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Shutdown()
{
    if (FMOD_OS_Net_Init_Count > 0)
    {
        FMOD_OS_Net_Init_Count--;
        if (FMOD_OS_Net_Init_Count == 0)
        {
            if (resolve_crit)
            {
                FMOD_OS_CriticalSection_Free(resolve_crit);
                resolve_crit = NULL;
				WSACleanup();
            }
        }
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Create a connection with the host and port specified
 
	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Socket returned will be in standard blocking mode 

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Connect(const char *host, const unsigned short port, void **handle)
{
    FMOD_RESULT          result     = FMOD_OK;
    int                  sock       = -1;
    struct sockaddr_in   server;
    struct timeval       tv;
    fd_set               writefd;
	HANDLE				 hAsyncTaskHandle;
    unsigned int         timeout;
    u_long               nonblocking = 1;
    unsigned int         thisTime = 0, elapsedtime = 0;


    timeout = FMOD_Net_Timeout;

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock == -1)
    {
        return FMOD_ERR_MEMORY;
    }

	*handle = (void *)sock;

    memset(&server, 0, sizeof(struct sockaddr_in));
    *((unsigned long *)&server.sin_addr)  = inet_addr(host);

    /*
        If the host address was not an IP, do a hostname lookup
    */
    if (*((unsigned long *)&server.sin_addr) == INADDR_NONE)
    {
        result = FMOD_OS_CriticalSection_Enter(resolve_crit);
        if (result != FMOD_OK)
        {
            closesocket(sock);
            return result;
        }

		char buf[MAXGETHOSTSTRUCT];
        memset(buf, 0, sizeof(buf));
        hAsyncTaskHandle = WSAAsyncGetHostByName(NULL, 0, host, buf, sizeof(buf));

		unsigned int lasttime;

		FMOD_OS_Time_GetMs(&lasttime);


        while (((struct hostent*)buf)->h_name == NULL)
        {
            FMOD_OS_Time_GetMs(&thisTime);

            lasttime = thisTime;
            elapsedtime += thisTime - lasttime;

            if (elapsedtime >= timeout)
            {
                WSACancelAsyncRequest(hAsyncTaskHandle);
                FMOD_OS_CriticalSection_Leave(resolve_crit);

                return FMOD_ERR_NET_URL;
            }

            FMOD_OS_Time_Sleep(10);
        }

        *((unsigned long*)&server.sin_addr) = *(unsigned long*)((struct hostent*)buf)->h_addr;
        FMOD_OS_CriticalSection_Leave(resolve_crit);
    }

	server.sin_family = AF_INET;
	server.sin_port = htons(port);


	FD_ZERO(&writefd);
	FD_SET(sock, &writefd);
	tv.tv_sec = FMOD_Net_Timeout / 1000;
	tv.tv_usec = (FMOD_Net_Timeout % 1000) * 1000;

	/*
	Set the socket as nonblocking
	*/

	ioctlsocket(sock, FIONBIO, &nonblocking);
	
    int rc = connect(sock, (struct sockaddr*)&server, sizeof(server));
	if (rc == SOCKET_ERROR)
    {
		if (WSAGetLastError() != WSAEWOULDBLOCK)
        {
            closesocket(sock);
            return FMOD_ERR_NET_CONNECT;
        }
    }
    
    /*
        Select will block for timeout length, or return when connected (socket is writable)
        "sock + 1" ensures our socket file descriptor is checked, (checks descriptors from 0 to nfds - 1)
    */
    rc = select(NULL, NULL, &writefd, NULL, &tv);
    if (rc <= 0)
    {
        closesocket(sock);
        return FMOD_ERR_NET_CONNECT;
    }
    
    /*
        Set the socket back to blocking 
    */
	nonblocking = 0;
	ioctlsocket(sock, FIONBIO, &nonblocking);
    
    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Begin listening on the specified port

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Socket returned will be in non-blocking mode

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Listen(const unsigned short port, void **listenhandle)
{
	int                 sock          = -1;
    unsigned long       nonblocking   = 1;
    int                 reuseaddress  = 1;
    struct sockaddr_in  address;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1)
    {
        return FMOD_ERR_MEMORY;
    }

	/*
	Set the socket as nonblocking
	*/

	if (ioctlsocket(sock, FIONBIO, &nonblocking) == SOCKET_ERROR)
		return FMOD_ERR_NET_SOCKET_ERROR;
    
    memset(&address, 0, sizeof(struct sockaddr_in));
    address.sin_family                     = AF_INET;
    address.sin_port                       = htons(port);
    *((unsigned long *)&address.sin_addr)  = htonl(INADDR_ANY);
    
    /*
        Enable address reuse for the socket (avoids TIME_WAIT of lingering sockets)
    */
/*    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuseaddress, sizeof(reuseaddress)) == SOCKET_ERROR)
    {
        closesocket(sock);
        return FMOD_ERR_NET_SOCKET_ERROR;        
    }*/

	if (bind(sock, (struct sockaddr*)&address, sizeof(address)) == SOCKET_ERROR)
	{
        //closesocket(sock);
        return FMOD_ERR_NET_SOCKET_ERROR;
	}
    
	if (listen(sock, 3) == SOCKET_ERROR)
	{
        //closesocket(sock);
        return FMOD_ERR_NET_SOCKET_ERROR;
	}
    
    *listenhandle = (void *)sock;    
    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Accept a pending connection from the listen queue
 
	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Socket returned will be in non-blocking mode.

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Accept(const void *listenhandle, void **clienthandle)
{
    int listensocket  = (FMOD_SINT_NATIVE)listenhandle;
    HANDLE clientsocket  = 0;
    int flags         = 0;
    
    if (listenhandle == (void*)SOCKET_ERROR)
    {
        return FMOD_ERR_NET_SOCKET_ERROR;
    }
    /*if (clienthandle == NULL)
    {
        return FMOD_ERR_INVALID_PARAM;
    }*/
    
    clientsocket = (HANDLE)accept(listensocket, NULL, NULL);
    if (clientsocket == (void*)SOCKET_ERROR)
    {
        if (WSAGetLastError() == WSAEWOULDBLOCK)
        {
            return FMOD_ERR_NET_WOULD_BLOCK;
        }
        else
        {
            return FMOD_ERR_NET_SOCKET_ERROR;
        }
    }
    
    /*
        Set the socket as nonblocking, on some platforms the socket implementation doesn't
        copy the non blocking flag from the listen socket
    */
    /*ioctlsocket(sock, FIONBIO, &flags);*/

    *clienthandle = (void *)clientsocket;
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Close(const void *handle)
{
    int sock = (FMOD_SINT_NATIVE)handle;

    if (sock != SOCKET_ERROR)
    {
        closesocket(sock);
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Net_Write(const void *handle, const char *buf, const unsigned int len, unsigned int *byteswritten)
{
    int sock          = (FMOD_SINT_NATIVE)handle;
    int written       = 0;
    int bytestowrite  = len;
    
    if (handle == (void *)SOCKET_ERROR)
    {
        return FMOD_ERR_NET_SOCKET_ERROR;
    }
    /*if (buf == NULL || len <= 0)
    {
        return FMOD_ERR_INVALID_PARAM;    
    }
    if (byteswritten == NULL)
    {
        return FMOD_ERR_INVALID_PARAM;
    }*/

	*byteswritten = 0;

	if (len == 0)
		return FMOD_OK;
    
    while (bytestowrite)
    {
        written = send(sock, buf, bytestowrite, 0);
        if (written == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAEWOULDBLOCK)
            {
                return FMOD_ERR_NET_WOULD_BLOCK;
            }
            else
            {
                return FMOD_ERR_NET_SOCKET_ERROR;
            }
        }

        *byteswritten += written;
        bytestowrite -= written;
        buf += written;
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT FMOD_OS_Net_Read(const void *handle, char *buf, const unsigned int len, unsigned int *bytesread)
{
    int sock         = (FMOD_SINT_NATIVE)handle;
    int read         = 0;
    int bytestoread  = len;

    if (handle == (void*)SOCKET_ERROR)
    {
        return FMOD_ERR_NET_SOCKET_ERROR;
    }
    if (buf == NULL || len == 0)
    {
        return FMOD_ERR_INVALID_PARAM;    
    }    
    /*if (bytesread == NULL)
    {
        return FMOD_ERR_INVALID_PARAM;
    }*/
    
    *bytesread = 0;

    while (bytestoread)
    {
        read = recv(sock, buf, bytestoread, 0);

        if (read == SOCKET_ERROR)
        {
            if (WSAGetLastError() == WSAEWOULDBLOCK)
            {
                return FMOD_ERR_NET_WOULD_BLOCK;
            }
            else
            {
                return FMOD_ERR_NET_SOCKET_ERROR;   
            }
        }
        else if (read == 0)
        {
            /*
                Connection closed gracefully
            */
            return FMOD_ERR_FILE_EOF;
        }
        else
        {
            *bytesread  += read;
            bytestoread -= read;
            buf += read;
        }
    }

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
]
*/
FMOD_RESULT FMOD_OS_Net_ReadLine(const void *handle, char *buf, const unsigned int len)
{
    FMOD_RESULT  result  = FMOD_OK;
    unsigned int pos     = 0;
    unsigned int read    = 0;
    char         c       = 0;
	int          bytesread = 0;
	int          bytestoread = 0;
	char         *pbuf;


    if (handle == (void *)SOCKET_ERROR)
    {
        return FMOD_ERR_NET_SOCKET_ERROR;
    }
    /*if (buf == NULL || len <= 0)
    {
        return FMOD_ERR_INVALID_PARAM;    
    }*/     
    
    buf[0] = 0;

	if (!len)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

    while (pos < len)
    {
		pbuf = &c;
		bytestoread = 1;
		bytesread = 0;

		read = recv((FMOD_SINT_NATIVE)handle, pbuf, 1, 0);

		if (read == SOCKET_ERROR)
		{
			if (WSAGetLastError() == WSAEWOULDBLOCK)
			{
				return FMOD_ERR_NET_WOULD_BLOCK;
			}
		}

		if (read != 0)
		{
			bytesread += read;
			bytestoread -= read;
			pbuf += read;

			if (bytestoread)
				continue;
		}
		
        if (read == 1)
        {
            if (c == '\n')
            {
                break;
            }
            else if (c != '\r')
            {
                buf[pos++] = c;
            }
        }
        else
        {
            break;
        }
    }

    if (pos >= len)
    {
        pos = len - 1;
    }

    buf[pos] = 0;

    return FMOD_OK;
}

#endif // FMOD_SUPPORT_NET
