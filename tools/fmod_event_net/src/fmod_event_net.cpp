/*
    fmod_event_net.cpp - Network event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2005-2006.
*/

#include "fmod_settings.h"
#include "fmod_event_net.hpp"
#include "../../../src/fmod_systemi.h"
#include "../../fmod_event/src/fmod_eventi.h"
#include "../../fmod_event/src/fmod_eventsystemi.h"
#include "../../fmod_event/src/fmod_eventcategoryi.h"
#include "fmod_event_neti.h"
#include "fmod_event_net_host.h"
#include "fmod_event_net_target.h"
#include "fmod_string.h"


/*
[API]
[
	[DESCRIPTION]
    This function initializes the NetEventSystem and prepares it to accept incoming connections.
    NOTE: This function must be called before any other NetEventSystem functions.

	[PARAMETERS]
    'eventsystem'       A pointer to a user-created EventSystem object.
    'port'              The TCP port that the NetEventSystem will use to accept incoming connections. 0 = use default port which is 17997.
 
	[RETURN_VALUE]

	[REMARKS]
    Specify 0 for the port unless you have a good reason not to. Make sure that whatever port you specify is not blocked.

    [PLATFORMS]
    
	[SEE_ALSO]
    FMOD_NetEventSystem_Update
    FMOD_NetEventSystem_Shutdown
    FMOD_NetEventSystem_GetVersion
]
*/
FMOD_RESULT F_API FMOD_NetEventSystem_Init(FMOD_EVENTSYSTEM *eventsystem, unsigned short port)
{
    return FMOD::NetEventSystem_Init((FMOD::EventSystem *)eventsystem, port);
}


/*
[API]
[
	[DESCRIPTION]
    Update the NetEventSystem.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    You must call this function once a frame just after you call EventSystem::update.

    [PLATFORMS]
    
	[SEE_ALSO]
    FMOD_NetEventSystem_Init
    FMOD_NetEventSystem_Shutdown
]
*/
FMOD_RESULT F_API FMOD_NetEventSystem_Update()
{
    return FMOD::NetEventSystem_Update();
}


/*
[API]
[
	[DESCRIPTION]
    Shut down the NetEventSystem.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Call this function after you call EventSystem::release.

    [PLATFORMS]
    
	[SEE_ALSO]
    FMOD_NetEventSystem_Init
]
*/
FMOD_RESULT F_API FMOD_NetEventSystem_Shutdown()
{
    return FMOD::NetEventSystem_Shutdown();
}


/*
[API]
[
	[DESCRIPTION]
    Get the NetEventSystem version number.

	[PARAMETERS]
    'version'       A pointer to an integer to receive the version number
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    
	[SEE_ALSO]
    FMOD_NetEventSystem_Init
]
*/
FMOD_RESULT F_API FMOD_NetEventSystem_GetVersion(unsigned int *version)
{
    return FMOD::NetEventSystem_GetVersion(version);
}


namespace FMOD
{

static const int FMOD_EVENT_NET_MAXNAMELEN = 256;

bool            sEventNetInitialised = false;
EventNetHost   *gEventNetHost        = 0;
EventNetTarget *gEventNetTarget      = 0;


void EventNet_Init()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNet_Init", "\n"));

    if (!sEventNetInitialised)
    {
        FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNet_Init", "initialising\n"));

        gEventNetHost        = 0;
        gEventNetTarget      = 0;
        sEventNetInitialised = true;
    }
}


FMOD_RESULT F_API NetEventSystem_Shutdown()
{
    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Shutdown", "\n"));

    if (sEventNetInitialised)
    {
        if (gEventNetHost)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Shutdown", "releasing host\n"));

            gEventNetHost->release();
            delete gEventNetHost;
            gEventNetHost = 0;
        }

        if (gEventNetTarget)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Shutdown", "releasing target\n"));

            gEventNetTarget->release();
            delete gEventNetTarget;
            gEventNetTarget = 0;
        }

        sEventNetInitialised = false;
    }

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Shutdown", "ok\n"));

    return FMOD_OK;
}


FMOD_RESULT F_API EventNet_InitHost(const char *url, NetEventSystem **neteventsystem)
{
    FMOD_RESULT result;

    SystemI::getGlobals(&gGlobal);

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNet_InitHost", "\n"));

    if (!url || !neteventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (gEventNetHost)
    {
        return FMOD_ERR_INITIALIZED;
    }

    *neteventsystem = 0;

    EventNet_Init();

    gEventNetHost = new EventNetHost;
    if (!gEventNetHost)
    {
        return FMOD_ERR_MEMORY;
    }

    result = gEventNetHost->init(url);
    if (result != FMOD_OK)
    {
        delete gEventNetHost;
        gEventNetHost = 0;
        return result;
    }

    *neteventsystem = gEventNetHost->mNetEventSystem;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "EventNet_InitHost", "ok\n"));

    return result;
}


FMOD_RESULT F_API NetEventSystem_Init(EventSystem *eventsystem, unsigned short port)
{
    FMOD_RESULT result;

    SystemI::getGlobals(&gGlobal);

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Init", "\n"));

    if (gEventNetTarget)
    {
        return FMOD_ERR_INITIALIZED;
    }

    EventNet_Init();

    gEventNetTarget = new EventNetTarget;
    if (!gEventNetTarget)
    {
        return FMOD_ERR_MEMORY;
    }

    result = gEventNetTarget->init(port);
    if (result != FMOD_OK)
    {
        return result;
    }

    gEventNetTarget->mEventSystem = (EventSystemI *)eventsystem;

    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Init", "ok\n"));

    return FMOD_OK;
}


FMOD_RESULT F_API NetEventSystem_Update()
{
    FMOD_RESULT result;

    if (gEventNetHost)
    {
        result = gEventNetHost->update();
        if (result != FMOD_OK)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Update", "gEventNetHost->update failed (%d)\n", result));
            return result;
        }
    }

    if (gEventNetTarget)
    {
        result = gEventNetTarget->update();
        if (result != FMOD_OK)
        {
            FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Update", "gEventNetTarget->update failed (%d)\n", result));
            return result;
        }

        if (gEventNetTarget->mEventSystem)
        {
            if (gEventNetTarget->mEventSystem->m_flags & EVENTSYSTEM_FLAGS_AUDITION)
            {
                result = gEventNetTarget->mEventSystem->update();
                if (result != FMOD_OK && result != FMOD_ERR_UNINITIALIZED)
                {
                    FLOG((FMOD_DEBUG_LEVEL_LOG, __FILE__, __LINE__, "NetEventSystem_Update", "gEventNetTarget->mEventSystem->update failed (%d)\n", result));
                    return result;
                }
            }
        }
    }

    return FMOD_OK;
}


FMOD_RESULT F_API NetEventSystem_GetVersion(unsigned int *version)
{
    if (!version)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *version = FMOD_EVENT_NET_VERSION;

    return FMOD_OK;
}


FMOD_RESULT F_API EventNet_TargetGetEventSystemObject(EventSystem **eventsystem)
{
    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *eventsystem = gEventNetTarget ? gEventNetTarget->mEventSystem : 0;

    return FMOD_OK;
}


/*===================================================================*/


NetEventSystemI::NetEventSystemI()
{
}


FMOD_RESULT NetEventSystemI::releaseInternal()
{
    FMOD_RESULT     result;
    LinkedListNode *node, *nextnode;

    for (node = mEventGroupHead.getNext(); node && (node != &mEventGroupHead); node = nextnode)
    {
        nextnode = node->getNext();

        result = ((NetEventGroupI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }

        node->removeNode();
        delete node;
    }

    for (node = mEventCategoryHead.getNext(); node && (node != &mEventCategoryHead); node = nextnode)
    {
        nextnode = node->getNext();

        result = ((NetEventCategoryI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }

        node->removeNode();
        delete node;
    }

    return FMOD_OK;
}


NetEventGroupI *NetEventSystemI::findGroup(const char *name, EventGroup *remotethis)
{
    for (LinkedListNode *node = mEventGroupHead.getNext(); node != &mEventGroupHead; node = node->getNext())
    {
        if (name && ((NetEventGroupI *)node)->mName)
        {
            if (!FMOD_strcmp(name, ((NetEventGroupI *)node)->mName))
            {
                return (NetEventGroupI *)node;
            }
        }
        else if (((NetEventGroupI *)node)->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return (NetEventGroupI *)node;
        }
    }

    return 0;
}


NetEventCategoryI *NetEventSystemI::findCategory(const char *name, EventCategory *remotethis)
{
    for (LinkedListNode *node = mEventCategoryHead.getNext(); node != &mEventCategoryHead; node = node->getNext())
    {
        if (name && ((NetEventCategoryI *)node)->mName)
        {
            if (!FMOD_strcmp(name, ((NetEventCategoryI *)node)->mName))
            {
                return (NetEventCategoryI *)node;
            }
        }
        else if (((NetEventCategoryI *)node)->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return (NetEventCategoryI *)node;
        }
    }

    return 0;
}


FMOD_RESULT NetEventSystemI::targetObjectCommand(char *name, int command, int paramlen, void *param, bool waitforreply)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int command;
        int paramlen;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    int cmdlen = sizeof(cmdstruct) + ((FMOD_strlen(name) + 1) + 3 & ~3);
    int paramoffset;

    paramoffset = cmdlen;
    cmdlen     += paramlen;

    cmdstruct *cmd = (cmdstruct *)calloc(cmdlen, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    memset(&cmdret, 0, sizeof(cmdret));

    cmd->header.length  = cmdlen;
    cmd->header.id      = CMD_NETEVENTSYSTEMI_TARGETOBJECTCOMMAND;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;
    cmd->command  = command;
    cmd->paramlen = paramlen;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);
    memcpy((char *)cmd + paramoffset, (char *)param, paramlen);

    if (waitforreply)
    {
        cmd->header.flags = 0;
    }
    else
    {
        cmd->header.flags = FMOD_EVENT_NET_CMDRETURN;
    }

    cmdret.header.flags = 0;
    
#ifdef PLATFORM_ENDIAN_BIG
    cmd->command = FMOD_SWAPENDIAN_DWORD(cmd->command);
    cmd->paramlen = FMOD_SWAPENDIAN_DWORD(cmd->paramlen);
#endif

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::init(int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_OUTPUTTYPE platform, FMOD_EVENT_INITFLAGS eventflags)
{
    FMOD_RESULT result;
    int         extrasize = 0;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int maxchannels;
        FMOD_INITFLAGS flags;
        void *extradriverdata;
        FMOD_EVENT_INITFLAGS eventflags;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + extrasize, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + extrasize;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_INIT;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->maxchannels = maxchannels;
    cmd->flags = flags;
    cmd->extradriverdata = extradriverdata;
    cmd->eventflags = eventflags;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->maxchannels = FMOD_SWAPENDIAN_DWORD(cmd->maxchannels);
    cmd->flags       = (FMOD_INITFLAGS)FMOD_SWAPENDIAN_DWORD(cmd->flags);
    cmd->eventflags  = (FMOD_EVENT_INITFLAGS)FMOD_SWAPENDIAN_DWORD(cmd->eventflags);
#endif

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::release()
{
    if (m_flags & EVENTSYSTEM_FLAGS_AUDITION)
    {
        FMOD_RESULT result;

    #ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
        {
            EventNetCmdHeader header;
            FMOD_RESULT result;
        } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    #ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
        {
            EventNetCmdHeader header;
        } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

        cmd.header.length = sizeof(cmd);
        cmd.header.flags = 0;
        cmd.header.id = CMD_NETEVENTSYSTEMI_RELEASE;
        cmd.header.cmdret = (FMOD_UINT64)&cmdret;
        cmd.header.thisptr = mRemoteThis;

        cmdret.header.flags = 0;

        result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
        if (result != FMOD_OK)
        {
            releaseInternal();
            return result;
        }
        
#ifdef PLATFORM_ENDIAN_BIG
        {
            int res = cmdret.result;
            cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        }
#endif        
        
        if (cmdret.result != FMOD_OK)
        {
            releaseInternal();
            return cmdret.result;
        }
    }

    return releaseInternal();
}


FMOD_RESULT NetEventSystemI::update()
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_UPDATE;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::setMediaPath(const char *path)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(path) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(path) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_SETMEDIAPATH;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), path);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::setPluginPath(const char *path)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(path) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(path) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_SETPLUGINPATH;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), path);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

    free(cmd);
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getVersion(unsigned int *version)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int version;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_GETVERSION;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    cmdret.version = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(cmdret.version);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *version = cmdret.version;

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::load(const char *filename, FMOD_EVENT_LOADINFO *loadinfo)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int sounddefentrylimit;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    int cmdlen;
    if (loadinfo)
    {
        cmdlen = sizeof(cmdstruct) + FMOD_strlen(filename) + 1 + (loadinfo->encryptionkey ? (FMOD_strlen(loadinfo->encryptionkey) + 1) : 1);
    }
    else
    {
        cmdlen = sizeof(cmdstruct) + FMOD_strlen(filename) + 1 + 1;
    }
    cmdstruct *cmd = (cmdstruct *)calloc(cmdlen, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = cmdlen;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_LOAD;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

//  cmd->sounddefentrylimit = loadinfo ? loadinfo->sounddefentrylimit : 0;   // Not supported
    cmd->sounddefentrylimit = 0;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), filename);
    if (loadinfo && loadinfo->encryptionkey)
    {
        FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct) + FMOD_strlen(filename) + 1, loadinfo->encryptionkey);
    }
    else
    {
        *(((char *)cmd) + sizeof(cmdstruct) + FMOD_strlen(filename) + 1) = 0;
    }

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::unload()
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_UNLOAD;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    
    
    if (cmdret.result != FMOD_OK)
    {
        return cmdret.result;
    }

    return releaseInternal();
}


/*AJS
FMOD_RESULT NetEventSystemI::getGroup(const char *name, FMOD_EVENT_MODE eventmode, NetEventGroup **group)
{
    FMOD_RESULT result;

    *group = findGroup(name, 0);
    if (*group)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_GETGROUP;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->eventmode = eventmode;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *group = findGroup(0, cmdret.eventgroup);
        if (*group)
        {
            return FMOD_OK;
        }

        *group = new NetEventGroupI(cmdret.eventgroup);
        if (!*group)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventGroupI *)(*group))->addAfter(&mEventGroupHead);

        ((NetEventGroupI *)(*group))->mName = FMOD_strdup(name);
        if (!((NetEventGroupI *)(*group))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getGroupByIndex(int index, FMOD_EVENT_MODE eventmode, NetEventGroup **group)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_GETGROUPBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;
    cmd.eventmode = eventmode;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *group = findGroup(0, cmdret.eventgroup);
        if (*group)
        {
            return FMOD_OK;
        }

        *group = new NetEventGroupI(cmdret.eventgroup);
        if (!*group)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventGroupI *)(*group))->addAfter(&mEventGroupHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getCategory(const char *name, NetEventCategory **category)
{
    FMOD_RESULT result;

    *category = findCategory(name, 0);
    if (*category)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_GETCATEGORY;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *category = findCategory(0, cmdret.eventcategory);
        if (*category)
        {
            return FMOD_OK;
        }

        *category = new NetEventCategoryI(cmdret.eventcategory);
        if (!*category)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventCategoryI *)(*category))->addAfter(&mEventCategoryHead);

        ((NetEventCategoryI *)(*category))->mName = FMOD_strdup(name);
        if (!((NetEventCategoryI *)(*category))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getCategoryByIndex(int index, NetEventCategory **category)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_GETCATEGORYBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *category = findCategory(0, cmdret.eventcategory);
        if (*category)
        {
            return FMOD_OK;
        }

        *category = new NetEventCategoryI(cmdret.eventcategory);
        if (!*category)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventCategoryI *)(*category))->addAfter(&mEventCategoryHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getSystemObject(System **system)
{
    return FMOD_ERR_UNIMPLEMENTED;
}
AJS*/


FMOD_RESULT NetEventSystemI::getEvent(const char *name, FMOD_EVENT_MODE eventmode, NetEvent **event)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_GETEVENT;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->eventmode = eventmode;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd->eventmode);
#endif    

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *event = new NetEventI(cmdret.event);
        if (!*event)
        {
            return FMOD_ERR_MEMORY;
        }

        ((NetEventI *)(*event))->mName = FMOD_strdup(name);
        if (!((NetEventI *)(*event))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::set3DNumListeners(int numlisteners)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int numlisteners;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_SET3DNUMLISTENERS;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.numlisteners = numlisteners;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.numlisteners = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(cmd.numlisteners);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::get3DNumListeners(int *numlisteners)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int numlisteners;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_GET3DNUMLISTENERS;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }
    
#ifdef PLATFORM_ENDIAN_BIG
    cmdret.numlisteners = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(cmdret.numlisteners);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif    

    *numlisteners = cmdret.numlisteners;

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int listener;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
        FMOD_VECTOR forward;
        FMOD_VECTOR up;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_SET3DLISTENERATTRIBUTES;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.listener = listener;
    memcpy(&cmd.pos, pos, sizeof(FMOD_VECTOR));
    memcpy(&cmd.vel, vel, sizeof(FMOD_VECTOR));
    memcpy(&cmd.forward, forward, sizeof(FMOD_VECTOR));
    memcpy(&cmd.up, up, sizeof(FMOD_VECTOR));

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.listener = FMOD_SWAPENDIAN_DWORD(cmd.listener);
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.z);
    FMOD_SWAPENDIAN_FLOAT(cmd.forward.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.forward.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.forward.z);
    FMOD_SWAPENDIAN_FLOAT(cmd.up.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.up.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.up.z);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
        FMOD_VECTOR forward;
        FMOD_VECTOR up;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int listener;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTSYSTEMI_GET3DLISTENERATTRIBUTES;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.listener = listener;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.listener = FMOD_SWAPENDIAN_DWORD(cmd.listener);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.z);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    memcpy(pos, &cmdret.pos, sizeof(FMOD_VECTOR));
    memcpy(vel, &cmdret.vel, sizeof(FMOD_VECTOR));
    memcpy(forward, &cmdret.forward, sizeof(FMOD_VECTOR));
    memcpy(up, &cmdret.up, sizeof(FMOD_VECTOR));

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::getRemotePointer(EventSystem **eventsystem)
{
    //AJS this never gets called......


    if (!eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *eventsystem = (EventSystem*)mRemoteThis;

    return FMOD_OK;
}


FMOD_RESULT NetEventSystemI::openFile(char *filename)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT       result;
        bool              writedata;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        unsigned int      remoteseq;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(filename) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(filename) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_OPENFILE;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->remoteseq = 0;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), filename);

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->remoteseq = FMOD_SWAPENDIAN_DWORD(cmd->remoteseq);
#endif

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::closeFile(char *filename)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        unsigned int      remoteseq;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(filename) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(filename) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_CLOSEFILE;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->remoteseq = 0;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), filename);

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->remoteseq = FMOD_SWAPENDIAN_DWORD(cmd->remoteseq);
#endif

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI::writeFileData(char *buffer, int buffersize)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + buffersize, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + buffersize;

    cmd->header.flags = FMOD_EVENT_NET_CMDRETURN;

    cmd->header.id = CMD_NETEVENTSYSTEMI_WRITEFILEDATA;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    memcpy(((char *)cmd) + sizeof(cmdstruct), buffer, buffersize);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    return result;
}

FMOD_RESULT NetEventSystemI::setLanguage(const char *language)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(language) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(language) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTSYSTEMI_SETLANGUAGE;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), language);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventSystemI_targetObjectCommand(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int command;
        int paramlen;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->command  = FMOD_SWAPENDIAN_DWORD(cmd->command);
    cmd->paramlen = FMOD_SWAPENDIAN_DWORD(cmd->paramlen);
#endif

    cmdret.header.length    = sizeof(cmdret);
    cmdret.header.flags     = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id        = cmd->header.id;
    cmdret.header.cmdret    = cmd->header.cmdret;
    cmdret.header.thisptr   = cmd->header.thisptr;

    char *objname = ((char *)cmd) + sizeof(cmdstruct);
    char *param   = objname + ((FMOD_strlen(objname) + 1) + 3 & ~3);

    // We need to cast the UINT64 thisptr through EventSystem to EventSystemI to resolve pointer shifting due to inheritance
    cmdret.result = ((EventSystemI *)(EventSystem *)cmd->header.thisptr)->targetObjectCommand(objname, cmd->command, cmd->paramlen, param);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmd->header.flags & FMOD_EVENT_NET_CMDRETURN)
    {
        return FMOD_OK;
    }
    else
    {
        return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
    }
}


FMOD_RESULT NetEventSystemI_init(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int maxchannels;
        FMOD_INITFLAGS flags;
        void *extradriverdata;
        FMOD_EVENT_INITFLAGS eventflags;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->maxchannels = FMOD_SWAPENDIAN_DWORD(cmd->maxchannels);
    cmd->flags       = (FMOD_INITFLAGS)FMOD_SWAPENDIAN_DWORD(cmd->flags);
    cmd->eventflags  = (FMOD_EVENT_INITFLAGS)FMOD_SWAPENDIAN_DWORD(cmd->eventflags);    
#endif
    cmd->extradriverdata = 0;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;

    cmdret.result = ((EventSystem *)cmd->header.thisptr)->init(cmd->maxchannels, cmd->flags, cmd->extradriverdata, cmd->eventflags);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_release(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;

    /*
        Don't actually call release here - just return ok
    */
    cmdret.result = FMOD_OK;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_update(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->update();

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_setMediaPath(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->setMediaPath(((char *)cmd) + sizeof(cmdstruct));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_setPluginPath(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->setPluginPath(((char *)cmd) + sizeof(cmdstruct));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getVersion(void *rawcmd)
{
    unsigned int version;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int version;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getVersion(&version);

    cmdret.version = version;

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.version = FMOD_SWAPENDIAN_DWORD(cmdret.version);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_load(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int sounddefentrylimit;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length        = sizeof(cmdret);
    cmdret.header.flags         = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id            = cmd->header.id;
    cmdret.header.cmdret        = cmd->header.cmdret;
    cmdret.header.thisptr       = cmd->header.thisptr;

    char *filename              = ((char *)cmd) + sizeof(cmdstruct);

    FMOD_EVENT_LOADINFO loadinfo;
    memset(&loadinfo, 0, sizeof(FMOD_EVENT_LOADINFO));
    loadinfo.size               = sizeof(FMOD_EVENT_LOADINFO);
//    loadinfo.sounddefentrylimit = cmd->sounddefentrylimit;
    loadinfo.sounddefentrylimit = 0.0f;
    loadinfo.encryptionkey      = filename + FMOD_strlen(filename) + 1;

    if (!loadinfo.encryptionkey[0])
    {
        loadinfo.encryptionkey = 0;
    }

    cmdret.result = ((EventSystem *)cmd->header.thisptr)->load(filename, &loadinfo, 0);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_unload(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->unload();

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


/*AJS
FMOD_RESULT NetEventSystemI_getGroup(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        bool cacheevent;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventGroup *eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getGroup(((char *)cmd) + sizeof(cmdstruct), cmd->cacheevent, &cmdret.eventgroup);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getGroupByIndex(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
        bool cacheevent;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventGroup *eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getGroupByIndex(cmd->index, cmd->cacheevent, &cmdret.eventgroup);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getCategory(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventCategory *eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getCategory(((char *)cmd) + sizeof(cmdstruct), &cmdret.eventcategory);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getCategoryByIndex(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventCategory *eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getCategoryByIndex(cmd->index, &cmdret.eventcategory);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getSystemObject(void *rawcmd)
{
    return FMOD_ERR_UNIMPLEMENTED;
}
AJS*/


FMOD_RESULT NetEventSystemI_getEvent(void *rawcmd)
{
    Event* event = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#pragma pack(1)
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif
#pragma pack()

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd->eventmode);    
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->getEvent(((char *)cmd) + sizeof(cmdstruct), cmd->eventmode, &event);
    cmdret.event = (FMOD_UINT64)event;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_set3DNumListeners(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int numlisteners;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->numlisteners = FMOD_SWAPENDIAN_DWORD(cmd->numlisteners);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->set3DNumListeners(cmd->numlisteners);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_get3DNumListeners(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int numlisteners;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->get3DNumListeners(&cmdret.numlisteners);

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.numlisteners = FMOD_SWAPENDIAN_DWORD(cmdret.numlisteners);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_set3DListenerAttributes(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int listener;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
        FMOD_VECTOR forward;
        FMOD_VECTOR up;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->listener = FMOD_SWAPENDIAN_DWORD(cmd->listener);
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.z);
    FMOD_SWAPENDIAN_FLOAT(cmd->forward.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->forward.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->forward.z);
    FMOD_SWAPENDIAN_FLOAT(cmd->up.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->up.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->up.z);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->set3DListenerAttributes(cmd->listener, &cmd->pos, &cmd->vel, &cmd->forward, &cmd->up);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_get3DListenerAttributes(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int listener;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
        FMOD_VECTOR forward;
        FMOD_VECTOR up;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->listener = FMOD_SWAPENDIAN_DWORD(cmd->listener);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventSystem *)cmd->header.thisptr)->get3DListenerAttributes(cmd->listener, &cmdret.pos, &cmdret.vel, &cmdret.forward, &cmdret.up);

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.forward.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.up.z);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_getRemotePointer(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 system;
        unsigned int flags;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length  = sizeof(cmdret);
    cmdret.header.flags   = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id      = cmd->header.id;
    cmdret.header.cmdret  = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result         = FMOD_OK;

    // We need to cast the EventSystemI to EventSystem first to resolve pointer shifting due to inheritance
    cmdret.system = (FMOD_UINT64)(EventSystem *)gEventNetTarget->mEventSystem;
    cmdret.flags  = gEventNetTarget->mEventSystem->getFlags();

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.flags  = FMOD_SWAPENDIAN_DWORD(cmdret.flags);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_openFile(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        unsigned int      remoteseq;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT       result;
        bool              writedata;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->remoteseq = FMOD_SWAPENDIAN_DWORD(cmd->remoteseq);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    // We need to cast the UINT64 thisptr through EventSystem to EventSystemI to resolve pointer shifting due to inheritance
    cmdret.result = ((EventSystemI *)(EventSystem *)cmd->header.thisptr)->openFile(((char *)cmd) + sizeof(cmdstruct));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_closeFile(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        unsigned int      remoteseq;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->remoteseq = FMOD_SWAPENDIAN_DWORD(cmd->remoteseq);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    // We need to cast the UINT64 thisptr through EventSystem to EventSystemI to resolve pointer shifting due to inheritance
    cmdret.result = ((EventSystemI *)(EventSystem *)cmd->header.thisptr)->closeFile(((char *)cmd) + sizeof(cmdstruct));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventSystemI_setLanguage(void *rawcmd)
{
    char *language;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    language = ((char *)cmd) + sizeof(cmdstruct);
    
    // We need to cast the UINT64 thisptr through EventSystem to EventSystemI to resolve pointer shifting due to inheritance
    cmdret.result = ((EventSystemI *)(EventSystem *)cmd->header.thisptr)->setLanguage(language);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}

FMOD_RESULT NetEventSystemI_writeFileData(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    // We need to cast the UINT64 thisptr through EventSystem to EventSystemI to resolve pointer shifting due to inheritance
    cmdret.result = ((EventSystemI *)(EventSystem *)cmd->header.thisptr)->writeFileData(((char *)cmd) + sizeof(cmdstruct), cmd->header.length - sizeof(cmdstruct));

    return FMOD_OK;
}
/*===================================================================*/


NetEventGroupI::NetEventGroupI(FMOD_UINT64 eventgroup)
{
    mRemoteThis = eventgroup;
    mName = 0;
}


FMOD_RESULT NetEventGroupI::releaseInternal()
{
    FMOD_RESULT     result;
    LinkedListNode *node, *nextnode;

    for (node = mEventGroupHead.getNext(); node && (node != &mEventGroupHead); node = nextnode)
    {
        nextnode = node->getNext();
        result = ((NetEventGroupI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        node->removeNode();
        delete node;
    }

    for (node = mEventHead.getNext(); node && (node != &mEventHead); node = nextnode)
    {
        nextnode = node->getNext();
        result = ((NetEventI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        node->removeNode();
        delete node;
    }

    if (mName)
    {
        FMOD_Memory_Free(mName);
        mName = 0;
    }

    return FMOD_OK;
}


NetEventGroupI *NetEventGroupI::findGroup(const char *name, EventGroup *remotethis)
{
    NetEventGroupI *current = (NetEventGroupI *)mEventGroupHead.getNext();
    while (current != &mEventGroupHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventGroupI *)current->getNext();
    }

    return 0;
}


NetEventI *NetEventGroupI::findEvent(const char *name, Event *remotethis)
{
    NetEventI *current = (NetEventI *)mEventHead.getNext();
    while (current != &mEventHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventI *)current->getNext();
    }

    return 0;
}


FMOD_RESULT NetEventGroupI::loadEventData(FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_RESOURCE resource;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length   = sizeof(cmd);
    cmd.header.flags    = 0;
    cmd.header.id       = CMD_NETEVENTGROUPI_LOADEVENTDATA;
    cmd.header.cmdret   = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr  = mRemoteThis;

    cmd.resource = resource;
    cmd.eventmode = eventmode;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    unsigned int res = (unsigned int)cmd.resource;
    cmd.resource = (FMOD_EVENT_RESOURCE)FMOD_SWAPENDIAN_DWORD(res);
    cmd.eventmode = FMOD_SWAPENDIAN_DWORD(cmd.eventmode);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::freeEventData()
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length   = sizeof(cmd);
    cmd.header.flags    = 0;
    cmd.header.id       = CMD_NETEVENTGROUPI_FREEEVENTDATA;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr  = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif 

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::getInfo(int *index, char **name)
{
    FMOD_RESULT result;

    if (mName)
    {
        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }

        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTGROUPI_GETINFO;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        mIndex = cmdret.index;
        mName = FMOD_strdup(cmdret.name);
        if (!mName)
        {
            return FMOD_ERR_MEMORY;
        }

        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::getGroup(const char *name, FMOD_EVENT_MODE eventmode, NetEventGroup **group)
{
    FMOD_RESULT result = FMOD_OK;

    *group = findGroup(name, 0);
    if (*group)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTGROUPI_GETGROUP;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->eventmode = eventmode;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *group = findGroup(0, (EventGroup*)cmdret.eventgroup);
        if (*group)
        {
            return FMOD_OK;
        }

        *group = new NetEventGroupI(cmdret.eventgroup);
        if (!*group)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventGroupI *)(*group))->addAfter(&mEventGroupHead);

        ((NetEventGroupI *)(*group))->mName = FMOD_strdup(name);
        if (!((NetEventGroupI *)(*group))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::getGroupByIndex(int index, FMOD_EVENT_MODE eventmode, NetEventGroup **group)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTGROUPI_GETGROUPBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;
    cmd.eventmode = eventmode;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.index = FMOD_SWAPENDIAN_DWORD(cmd.index);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *group = findGroup(0, (EventGroup*)cmdret.eventgroup);
        if (*group)
        {
            return FMOD_OK;
        }

        *group = new NetEventGroupI(cmdret.eventgroup);
        if (!*group)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventGroupI *)(*group))->addAfter(&mEventGroupHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::getEvent(const char *name, FMOD_EVENT_MODE eventmode, NetEvent **event)
{
    FMOD_RESULT result;

    *event = findEvent(name, 0);
    if (*event)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTGROUPI_GETEVENT;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->eventmode = eventmode;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd->eventmode);
#endif

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *event = findEvent(0, (Event*)cmdret.event);
        if (*event)
        {
            return FMOD_OK;
        }

        *event = new NetEventI(cmdret.event);
        if (!*event)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventI *)(*event))->addAfter(&mEventHead);

        ((NetEventI *)(*event))->mName = FMOD_strdup(name);
        if (!((NetEventI *)(*event))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI::getEventByIndex(int index, FMOD_EVENT_MODE eventmode, NetEvent **event)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTGROUPI_GETEVENTBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;
    cmd.eventmode = eventmode;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.index = FMOD_SWAPENDIAN_DWORD(cmd.index);
    cmd.eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd.eventmode);    
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *event = findEvent(0, (Event*)cmdret.event);
        if (*event)
        {
            return FMOD_OK;
        }

        *event = new NetEventI(cmdret.event);
        if (!*event)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventI *)(*event))->addAfter(&mEventHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventGroupI_loadEventData(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_RESOURCE resource;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    unsigned int res = (unsigned int)cmd->resource;
    cmd->resource = (FMOD_EVENT_RESOURCE)FMOD_SWAPENDIAN_DWORD(res);
    cmd->eventmode = FMOD_SWAPENDIAN_DWORD(cmd->eventmode);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->loadEventData(cmd->resource, cmd->eventmode);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif 

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_freeEventData(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->freeEventData();

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif 

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_getInfo(void *rawcmd)
{
    char *name;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->getInfo(&cmdret.index, &name);

    FMOD_strncpy(cmdret.name, name, FMOD_EVENT_NET_MAXNAMELEN);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_getGroup(void *rawcmd)
{
    EventGroup *eventgroup = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        bool cacheevent;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->getGroup(((char *)cmd) + sizeof(cmdstruct), cmd->cacheevent, &eventgroup);
    cmdret.eventgroup = (FMOD_UINT64)eventgroup;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_getGroupByIndex(void *rawcmd)
{
    EventGroup *eventgroup = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int index;
        bool cacheevent;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventgroup;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->getGroupByIndex(cmd->index, cmd->cacheevent, &eventgroup);
    cmdret.eventgroup = (FMOD_UINT64)eventgroup;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_getEvent(void *rawcmd)
{
    Event* event = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd->eventmode);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->getEvent(((char *)cmd) + sizeof(cmdstruct), cmd->eventmode, &event);
    cmdret.event = (FMOD_UINT64)event;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventGroupI_getEventByIndex(void *rawcmd)
{
    Event* event = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int index;
        FMOD_EVENT_MODE eventmode;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 event;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
    cmd->eventmode = (FMOD_EVENT_MODE)FMOD_SWAPENDIAN_DWORD(cmd->eventmode);    
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventGroup *)cmd->header.thisptr)->getEventByIndex(cmd->index, cmd->eventmode, &event);
    cmdret.event = (FMOD_UINT64)event;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


/*===================================================================*/


NetEventCategoryI::NetEventCategoryI(FMOD_UINT64 eventcategory)
{
    mRemoteThis = eventcategory;
    mName = 0;
}


FMOD_RESULT NetEventCategoryI::releaseInternal()
{
    FMOD_RESULT     result;
    LinkedListNode *node, *nextnode;

    for (node = mEventCategoryHead.getNext(); node && (node != &mEventCategoryHead); node = nextnode)
    {
        nextnode = node->getNext();
        result = ((NetEventCategoryI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        node->removeNode();
        delete node;
    }

    for (node = mEventParameterHead.getNext(); node && (node != &mEventParameterHead); node = nextnode)
    {
        nextnode = node->getNext();
        result = ((NetEventParameterI *)node)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        node->removeNode();
        delete node;
    }

    if (mName)
    {
        FMOD_Memory_Free(mName);
        mName = 0;
    }

    return FMOD_OK;
}


NetEventCategoryI *NetEventCategoryI::findCategory(const char *name, EventCategory *remotethis)
{
    NetEventCategoryI *current = (NetEventCategoryI *)mEventCategoryHead.getNext();
    while (current != &mEventCategoryHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventCategoryI *)current->getNext();
    }

    return 0;
}


NetEventParameterI *NetEventCategoryI::findParameter(const char *name, EventParameter *remotethis)
{
    NetEventParameterI *current = (NetEventParameterI *)mEventParameterHead.getNext();
    while (current != &mEventParameterHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventParameterI *)current->getNext();
    }

    return 0;
}


FMOD_RESULT NetEventCategoryI::getInfo(int *index, char **name)
{
    FMOD_RESULT result;

    if (mName)
    {
        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }

        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETINFO;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        mIndex = cmdret.index;
        mName = FMOD_strdup(cmdret.name);
        if (!mName)
        {
            return FMOD_ERR_MEMORY;
        }

        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getCategory(const char *name, NetEventCategory **category)
{
    FMOD_RESULT result;

    *category = findCategory(name, 0);
    if (*category)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTCATEGORYI_GETCATEGORY;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *category = findCategory(0, (EventCategory*)cmdret.eventcategory);
        if (*category)
        {
            return FMOD_OK;
        }

        *category = new NetEventCategoryI(cmdret.eventcategory);
        if (!*category)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventCategoryI *)(*category))->addAfter(&mEventCategoryHead);

        ((NetEventCategoryI *)(*category))->mName = FMOD_strdup(name);
        if (!((NetEventCategoryI *)(*category))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getCategoryByIndex(int index, NetEventCategory **category)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETCATEGORYBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.index = FMOD_SWAPENDIAN_DWORD(cmd.index);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *category = findCategory(0, (EventCategory*)cmdret.eventcategory);
        if (*category)
        {
            return FMOD_OK;
        }

        *category = new NetEventCategoryI(cmdret.eventcategory);
        if (!*category)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventCategoryI *)(*category))->addAfter(&mEventCategoryHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getParameter(const char *name, NetEventParameter **parameter)
{
    FMOD_RESULT result;

    *parameter = findParameter(name, 0);
    if (*parameter)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTCATEGORYI_GETPARAMETER;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *parameter = findParameter(0, (EventParameter*)cmdret.eventparameter);
        if (*parameter)
        {
            return FMOD_OK;
        }

        *parameter = new NetEventParameterI(cmdret.eventparameter);
        if (!*parameter)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventParameterI *)(*parameter))->addAfter(&mEventParameterHead);

        ((NetEventParameterI *)(*parameter))->mName = FMOD_strdup(name);
        if (!((NetEventParameterI *)(*parameter))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getParameterByIndex(int index, NetEventParameter **parameter)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETPARAMETERBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.index = FMOD_SWAPENDIAN_DWORD(cmd.index);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *parameter = findParameter(0, (EventParameter*)cmdret.eventparameter);
        if (*parameter)
        {
            return FMOD_OK;
        }

        *parameter = new NetEventParameterI(cmdret.eventparameter);
        if (!*parameter)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventParameterI *)(*parameter))->addAfter(&mEventParameterHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::setVolume(float volume)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        float volume;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_SETVOLUME;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.volume = volume; 

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.volume);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getVolume(float *volume)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float volume;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETVOLUME;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.volume);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *volume = cmdret.volume;

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::setPitch(float pitch)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        float pitch;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_SETPITCH;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.pitch = pitch; 

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.pitch);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getPitch(float *pitch)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float pitch;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETPITCH;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pitch);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *pitch = cmdret.pitch;

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::setPaused(bool paused)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        bool paused;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_SETPAUSED;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.paused = paused; 

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI::getPaused(bool *paused)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        bool paused;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTCATEGORYI_GETPAUSED;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *paused = cmdret.paused;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventCategoryI_getInfo(void *rawcmd)
{
    char *name;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getInfo(&cmdret.index, &name);

    FMOD_strncpy(cmdret.name, name, FMOD_EVENT_NET_MAXNAMELEN);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getCategory(void *rawcmd)
{
    EventCategory *eventcategory = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getCategory(((char *)cmd) + sizeof(cmdstruct), &eventcategory);
    cmdret.eventcategory = (FMOD_UINT64)eventcategory;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getCategoryByIndex(void *rawcmd)
{
    EventCategory *eventcategory = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getCategoryByIndex(cmd->index, &eventcategory);
    cmdret.eventcategory = (FMOD_UINT64)eventcategory;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getParameter(void *rawcmd)
{
    #if 1
    return FMOD_ERR_UNIMPLEMENTED;
    #else
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventParameter *eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getParameter(((char *)cmd) + sizeof(cmdstruct), &cmdret.eventparameter);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
    #endif
}


FMOD_RESULT NetEventCategoryI_getParameterByIndex(void *rawcmd)
{
    #if 1
    return FMOD_ERR_UNIMPLEMENTED;
    #else
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventParameter *eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getParameterByIndex(cmd->index, &cmdret.eventparameter);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
    #endif
}


FMOD_RESULT NetEventCategoryI_setVolume(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        float volume;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->volume);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->setVolume(cmd->volume);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getVolume(void *rawcmd)
{
    float volume;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float volume;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getVolume(&volume);

    cmdret.volume = volume;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.volume);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_setPitch(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        float pitch;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->pitch);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->setPitch(cmd->pitch);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getPitch(void *rawcmd)
{
    float pitch;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float pitch;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getPitch(&pitch);

    cmdret.pitch = pitch;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pitch);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_setPaused(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        bool paused;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->setPaused((cmd->paused != 0));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventCategoryI_getPaused(void *rawcmd)
{
    bool paused;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        bool paused;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventCategory *)cmd->header.thisptr)->getPaused(&paused);
    cmdret.paused = paused;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


/*===================================================================*/


NetEventI::NetEventI(FMOD_UINT64 event)
{
    mRemoteThis = event;
    mName = 0;
}


FMOD_RESULT NetEventI::releaseInternal()
{
    FMOD_RESULT     result;
    LinkedListNode *current, *next;

    for (current = mEventParameterHead.getNext(); current && (current != &mEventParameterHead); current = next)
    {
        next = current->getNext();
        result = ((NetEventParameterI *)current)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        current->removeNode();
        delete current;
    }

    for (current = mEventCategoryHead.getNext(); current && (current != &mEventCategoryHead); current = next)
    {
        next = current->getNext();
        result = ((NetEventCategoryI *)current)->releaseInternal();
        if (result != FMOD_OK)
        {
            return result;
        }
        current->removeNode();
        delete current;
    }

    if (mName)
    {
        FMOD_Memory_Free(mName);
        mName = 0;
    }

    return FMOD_OK;
}


NetEventParameterI *NetEventI::findParameter(const char *name, EventParameter *remotethis)
{
    NetEventParameterI *current = (NetEventParameterI *)mEventParameterHead.getNext();
    while (current != &mEventParameterHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventParameterI *)current->getNext();
    }

    return 0;
}


NetEventCategoryI *NetEventI::findCategory(const char *name, EventCategory *remotethis)
{
    NetEventCategoryI *current = (NetEventCategoryI *)mEventCategoryHead.getNext();
    while (current != &mEventCategoryHead)
    {
        if (current->mName && name)
        {
            if (!FMOD_strcmp(current->mName, name))
            {
                return current;
            }
        }
        else if (current->mRemoteThis == (FMOD_UINT64)remotethis)
        {
            return current;
        }

        current = (NetEventCategoryI *)current->getNext();
    }

    return 0;
}


FMOD_RESULT NetEventI::updateEnvelopes(void *param)
{
    return FMOD_ERR_UNIMPLEMENTED;
}


FMOD_RESULT NetEventI::start()
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_START;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::stop(bool immediate)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        bool immediate;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_STOP;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    cmd.immediate = immediate; 

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::getInfo(int *index, char **name, char ***soundbanknames)
{
    FMOD_RESULT result;

    if (mName)
    {
        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }

        if (soundbanknames)
        {
            *soundbanknames = 0;
        }

        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETINFO;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        mIndex = cmdret.index;
        mName = FMOD_strdup(cmdret.name);
        if (!mName)
        {
            return FMOD_ERR_MEMORY;
        }

        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }

        if (soundbanknames)
        {
            *soundbanknames = 0;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::getParameter(const char *name, NetEventParameter **parameter)
{
    FMOD_RESULT result;

    *parameter = findParameter(name, 0);
    if (*parameter)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 parameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(name) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(name) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTI_GETPARAMETER;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), name);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }
    if (cmdret.result == FMOD_OK)
    {
        *parameter = findParameter(0, (EventParameter*)cmdret.parameter);
        if (*parameter)
        {
            return FMOD_OK;
        }

        *parameter = new NetEventParameterI(cmdret.parameter);
        if (!*parameter)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventParameterI *)(*parameter))->addAfter(&mEventParameterHead);

        ((NetEventParameterI *)(*parameter))->mName = FMOD_strdup(name);
        if (!((NetEventParameterI *)(*parameter))->mName)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::getParameterByIndex(int index, NetEventParameter **parameter)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 parameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETPARAMETERBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.index = index;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.index = FMOD_SWAPENDIAN_DWORD(cmd.index);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *parameter = findParameter(0, (EventParameter*)cmdret.parameter);
        if (*parameter)
        {
            return FMOD_OK;
        }

        *parameter = new NetEventParameterI(cmdret.parameter);
        if (!*parameter)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventParameterI *)(*parameter))->addAfter(&mEventParameterHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::getProperty(const char *propertyname, void *value, bool this_instance)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        bool this_instance;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)calloc(sizeof(cmdstruct) + FMOD_strlen(propertyname) + 1, 1);
    if (!cmd)
    {
        return FMOD_ERR_MEMORY;
    }

    cmd->header.length = sizeof(cmdstruct) + FMOD_strlen(propertyname) + 1;
    cmd->header.flags = 0;
    cmd->header.id = CMD_NETEVENTI_GETPROPERTY;
    cmd->header.cmdret  = (FMOD_UINT64)&cmdret;
    cmd->header.thisptr = mRemoteThis;

    cmd->this_instance = this_instance;
    FMOD_strcpy(((char *)cmd) + sizeof(cmdstruct), propertyname);

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(cmd, cmd->header.length);

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.value = FMOD_SWAPENDIAN_DWORD(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    free(cmd);

    if (result != FMOD_OK)
    {
        return result;
    }

    *((unsigned int *)value) = cmdret.value;    //AJS dubious...

    return cmdret.result;
}


FMOD_RESULT NetEventI::setPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int propertyindex;
        bool this_instance;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_SETPROPERTYBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.propertyindex = propertyindex;
    cmd.this_instance = this_instance;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.propertyindex = FMOD_SWAPENDIAN_DWORD(cmd.propertyindex);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.value = FMOD_SWAPENDIAN_DWORD(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *((unsigned int *)value) = cmdret.value;    //AJS dubious...

    return cmdret.result;
}


FMOD_RESULT NetEventI::getPropertyByIndex(int propertyindex, void *value, bool this_instance)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        int propertyindex;
        bool this_instance;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETPROPERTYBYINDEX;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.propertyindex = propertyindex;
    cmd.this_instance = this_instance;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    cmd.propertyindex = FMOD_SWAPENDIAN_DWORD(cmd.propertyindex);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.value = FMOD_SWAPENDIAN_DWORD(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *((unsigned int *)value) = cmdret.value;    //AJS dubious...

    return cmdret.result;
}


FMOD_RESULT NetEventI::getCategory(NetEventCategory **category)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 category;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETCATEGORY;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *category = findCategory(0, (EventCategory*)cmdret.category);
        if (*category)
        {
            return FMOD_OK;
        }

        *category = new NetEventCategoryI(cmdret.category);
        if (!*category)
        {
            return FMOD_ERR_MEMORY;
        }
        ((NetEventCategoryI *)(*category))->addAfter(&mEventCategoryHead);
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::setCallback(FMOD_EVENT_CALLBACK callback, void *userdata)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_CALLBACK callback;
        void *userdata;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_SETCALLBACK;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.callback = callback;
    cmd.userdata = userdata;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    unsigned int cb = (unsigned int)cmd.callback;
    cmd.callback = (FMOD_EVENT_CALLBACK)FMOD_SWAPENDIAN_DWORD(cb);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::setVolume(float volume)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        float volume;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_SETVOLUME;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.volume = volume; 

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.volume);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::getVolume(float *volume)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float volume;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETVOLUME;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.volume);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *volume = cmdret.volume;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::setPitch(float pitch)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        float pitch;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_SETPITCH;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.pitch = pitch; 

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.pitch);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::getPitch(float *pitch)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float pitch;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETPITCH;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pitch);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *pitch = cmdret.pitch;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::setPaused(bool paused)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        bool paused;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_SETPAUSED;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.paused = paused; 

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return cmdret.result;
}


FMOD_RESULT NetEventI::getPaused(bool *paused)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        bool paused;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETPAUSED;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *paused = cmdret.paused;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventI::set3DAttributes(const FMOD_VECTOR *pos, const FMOD_VECTOR *vel)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmd.header.id = CMD_NETEVENTI_SET3DATTRIBUTES;
    cmd.header.cmdret = 0;
    cmd.header.thisptr = mRemoteThis;

    memcpy(&cmd.pos, pos, sizeof(FMOD_VECTOR));
    memcpy(&cmd.vel, vel, sizeof(FMOD_VECTOR));

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmd.vel.z);
#endif

    return gEventNetHost->sendCommand(&cmd, cmd.header.length);
}


FMOD_RESULT NetEventI::get3DAttributes(FMOD_VECTOR *pos, FMOD_VECTOR *vel)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GET3DATTRIBUTES;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.z);    
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    memcpy(pos, &cmdret.pos, sizeof(FMOD_VECTOR));
    memcpy(vel, &cmdret.vel, sizeof(FMOD_VECTOR));

    return cmdret.result;
}


FMOD_RESULT NetEventI::getState(FMOD_EVENT_STATE *state)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_EVENT_STATE state;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETSTATE;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.state = (FMOD_EVENT_STATE)FMOD_SWAPENDIAN_DWORD(cmdret.state);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    *state = cmdret.state;

    return cmdret.result;
}


FMOD_RESULT NetEventI::getParentGroup(NetEventGroup **group)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventGroup *group;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTI_GETPARENTGROUP;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

//AJS    *group = cmdret.group;
    *group = 0;

    return cmdret.result;
}


FMOD_RESULT NetEventI_updateEnvelopes(void *rawcmd)
{
    EventGroup *group;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventGroup *group;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getParentGroup(&group);

    cmdret.group = group;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_start(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length  = sizeof(cmdret);
    cmdret.header.flags   = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id      = cmd->header.id;
    cmdret.header.cmdret  = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result         = ((Event *)cmd->header.thisptr)->start();

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_stop(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        bool immediate;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->stop((cmd->immediate != 0));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getInfo(void *rawcmd)
{
    char *name;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getInfo(&cmdret.index, &name, 0);

    FMOD_strncpy(cmdret.name, name, FMOD_EVENT_NET_MAXNAMELEN);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getParameter(void *rawcmd)
{
    EventParameter* eventparameter = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((Event *)cmd->header.thisptr)->getParameter(((char *)cmd) + sizeof(cmdstruct), &eventparameter);
    cmdret.eventparameter = (FMOD_UINT64)eventparameter;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getParameterByIndex(void *rawcmd)
{
    EventParameter* eventparameter = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventparameter;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((Event *)cmd->header.thisptr)->getParameterByIndex(cmd->index, &eventparameter);
    cmdret.eventparameter = (FMOD_UINT64)eventparameter;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getProperty(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getProperty(((char *)cmd) + sizeof(cmdstruct), &cmdret.value);

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.value = FMOD_SWAPENDIAN_DWORD(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getPropertyByIndex(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        int index;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        unsigned int value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    cmd->index = FMOD_SWAPENDIAN_DWORD(cmd->index);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getPropertyByIndex(cmd->index, &cmdret.value);

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.value = FMOD_SWAPENDIAN_DWORD(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getCategory(void *rawcmd)
{
    EventCategory *eventcategory = NULL;
    
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_UINT64 eventcategory;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    
    cmdret.result = ((Event *)cmd->header.thisptr)->getCategory(&eventcategory);
    cmdret.eventcategory = (FMOD_UINT64)eventcategory;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_setCallback(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_EVENT_CALLBACK callback;
        unsigned int userdata;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    unsigned int cb = (unsigned int)cmd->callback;
    cmd->callback = (FMOD_EVENT_CALLBACK)FMOD_SWAPENDIAN_DWORD(cb);
    cmd->userdata = FMOD_SWAPENDIAN_DWORD(cmd->userdata);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->setCallback(cmd->callback, (void *)cmd->userdata);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_setVolume(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        float volume;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->volume);
#endif

    EventI *event = (EventI *)cmd->header.thisptr;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = event->setVolume(cmd->volume);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    FMOD_RESULT result = gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);

    if (event->get_eventcallback())
    {
        event->callEventCallback(FMOD_EVENT_CALLBACKTYPE_NET_MODIFIED, (void *)FMOD_EVENTPROPERTY_VOLUME, *((void **)&cmd->volume));
    }

    return result;
}


FMOD_RESULT NetEventI_getVolume(void *rawcmd)
{
    float volume;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float volume;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getVolume(&volume);

    cmdret.volume = volume;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.volume);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_setPitch(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        float pitch;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->pitch);
#endif

    EventI *event = (EventI *)cmd->header.thisptr;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = event->setPitch(cmd->pitch, FMOD_EVENT_PITCHUNITS_RAW);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    FMOD_RESULT result = gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);

    if (event->get_eventcallback())
    {
        event->callEventCallback(FMOD_EVENT_CALLBACKTYPE_NET_MODIFIED, (void *)FMOD_EVENTPROPERTY_PITCH, *((void **)&cmd->pitch));
    }

    return result;
}


FMOD_RESULT NetEventI_getPitch(void *rawcmd)
{
    float pitch;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float pitch;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getPitch(&pitch);

    cmdret.pitch = pitch;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pitch);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_setPaused(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        bool paused;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->setPaused((cmd->paused != 0));

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getPaused(void *rawcmd)
{
    bool paused;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        bool paused;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getPaused(&paused);
    cmdret.paused = paused;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_set3DAttributes(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        FMOD_VECTOR       pos;
        FMOD_VECTOR       vel;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmd->vel.z);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->set3DAttributes(&cmd->pos, &cmd->vel);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_get3DAttributes(void *rawcmd)
{
    FMOD_VECTOR pos;
    FMOD_VECTOR vel;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_VECTOR pos;
        FMOD_VECTOR vel;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->get3DAttributes(&pos, &vel);
    
    memcpy(&cmdret.pos, &pos, sizeof(FMOD_VECTOR));
    memcpy(&cmdret.vel, &vel, sizeof(FMOD_VECTOR));

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.pos.z);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.x);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.y);
    FMOD_SWAPENDIAN_FLOAT(cmdret.vel.z);    
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getState(void *rawcmd)
{
    FMOD_EVENT_STATE state;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        FMOD_EVENT_STATE state;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getState(&state);
    cmdret.state = state;

#ifdef PLATFORM_ENDIAN_BIG
    cmdret.state = (FMOD_EVENT_STATE)FMOD_SWAPENDIAN_DWORD(cmdret.state);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventI_getParentGroup(void *rawcmd)
{
    EventGroup *group;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        EventGroup *group;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((Event *)cmd->header.thisptr)->getParentGroup(&group);

    cmdret.group = group;

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


/*===================================================================*/


NetEventParameterI::NetEventParameterI(FMOD_UINT64 eventparameter)
{
    mRemoteThis = eventparameter;
    mName = 0;
}


FMOD_RESULT NetEventParameterI::releaseInternal()
{
    if (mName)
    {
        FMOD_Memory_Free(mName);
        mName = 0;
    }

    return FMOD_OK;
}


FMOD_RESULT NetEventParameterI::getInfo(int *index, char **name)
{
    FMOD_RESULT result;

    if (mName)
    {
        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }

        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTPARAMETERI_GETINFO;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        mIndex = cmdret.index;
        mName = FMOD_strdup(cmdret.name);
        if (!mName)
        {
            return FMOD_ERR_MEMORY;
        }

        if (index)
        {
            *index = mIndex;
        }

        if (name)
        {
            *name = mName;
        }
    }

    return cmdret.result;
}


FMOD_RESULT NetEventParameterI::getRange(float *rangemin, float *rangemax)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float rangemin;
        float rangemax;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTPARAMETERI_GETRANGE;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.rangemin);
    FMOD_SWAPENDIAN_FLOAT(cmdret.rangemax);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *rangemin = cmdret.rangemin;
        *rangemax = cmdret.rangemax;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventParameterI::setValue(float value)
{
    FMOD_RESULT result;

    if (value == mValue)
    {
        return FMOD_OK;
    }

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        float value;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);

    cmd.header.flags = FMOD_EVENT_NET_CMDRETURN;

    cmd.header.id = CMD_NETEVENTPARAMETERI_SETVALUE;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmd.value = value;

    cmdret.header.flags = 0;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd.value);
#endif

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

    mValue = value;

    return FMOD_OK;
}


FMOD_RESULT NetEventParameterI::getValue(float *value)
{
    FMOD_RESULT result;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmd;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmd.header.length = sizeof(cmd);
    cmd.header.flags = 0;
    cmd.header.id = CMD_NETEVENTPARAMETERI_GETVALUE;
    cmd.header.cmdret = (FMOD_UINT64)&cmdret;
    cmd.header.thisptr = mRemoteThis;

    cmdret.header.flags = 0;

    result = gEventNetHost->sendCommand(&cmd, cmd.header.length);
    if (result != FMOD_OK)
    {
        return result;
    }

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    if (cmdret.result == FMOD_OK)
    {
        *value = cmdret.value;
    }

    return cmdret.result;
}


FMOD_RESULT NetEventParameterI_getInfo(void *rawcmd)
{
    char *name;

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        int index;
        char name[FMOD_EVENT_NET_MAXNAMELEN];
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventParameter *)cmd->header.thisptr)->getInfo(&cmdret.index, &name);

    FMOD_strncpy(cmdret.name, name, FMOD_EVENT_NET_MAXNAMELEN);

#ifdef PLATFORM_ENDIAN_BIG
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
        cmdret.index  = FMOD_SWAPENDIAN_DWORD(cmdret.index);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventParameterI_getRange(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float rangemin;
        float rangemax;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventParameter *)cmd->header.thisptr)->getRange(&cmdret.rangemin, &cmdret.rangemax);

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.rangemin);
    FMOD_SWAPENDIAN_FLOAT(cmdret.rangemax);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


FMOD_RESULT NetEventParameterI_setValue(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
        float value;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmd->value);
#endif

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventParameter *)cmd->header.thisptr)->setValue(cmd->value);

    return FMOD_OK;
}


FMOD_RESULT NetEventParameterI_getValue(void *rawcmd)
{
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    typedef struct
    {
        EventNetCmdHeader header;
    } FMOD_PACKED cmdstruct;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
    struct
    {
        EventNetCmdHeader header;
        FMOD_RESULT result;
        float value;
    } FMOD_PACKED cmdret;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

    cmdstruct *cmd = (cmdstruct *)rawcmd;

    cmdret.header.length = sizeof(cmdret);
    cmdret.header.flags = FMOD_EVENT_NET_CMDRETURN;
    cmdret.header.id = cmd->header.id;
    cmdret.header.cmdret = cmd->header.cmdret;
    cmdret.header.thisptr = cmd->header.thisptr;
    cmdret.result = ((EventParameter *)cmd->header.thisptr)->getValue(&cmdret.value);

#ifdef PLATFORM_ENDIAN_BIG
    FMOD_SWAPENDIAN_FLOAT(cmdret.value);
    {
        int res = cmdret.result;
        cmdret.result = (FMOD_RESULT)FMOD_SWAPENDIAN_DWORD(res);
    }
#endif

    return gEventNetTarget->sendCommand(&cmdret, cmdret.header.length);
}


}
