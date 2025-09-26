/*
    fmod_event_net_cmd.cpp - Network command definitions
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_CMD_H__
#define __FMOD_EVENT_NET_CMD_H__

#ifndef __FMOD_EVENT_NET_H__
#include "fmod_event_net.h"
#endif

#include "fmod_types.h"

#define FMOD_EVENT_NET_CMDQUEUESIZE (32 * 1024)
#define FMOD_EVENT_NET_MAXCMDSIZE   (31 * 1024)
#define FMOD_EVENT_NET_CMDCOMPLETE  1
#define FMOD_EVENT_NET_CMDRETURN    2

#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack(1)
#endif
typedef struct
{
    int          length;
    short        flags;
    short        id;
    FMOD_UINT64  cmdret;
    FMOD_UINT64  thisptr;

} FMOD_PACKED EventNetCmdHeader;
#ifdef FMOD_SUPPORT_PRAGMAPACK
#pragma pack()
#endif

typedef FMOD_RESULT (*FMOD_EVENT_NET_CMDCALLBACK)(void *rawcmd);

typedef struct
{
    int value;
    FMOD_EVENT_NET_CMDCALLBACK function;

} EventNetCmdFuncEntry;

extern EventNetCmdFuncEntry EventNetCmdFunctionTable[];

/*
    Command enumeration
*/
enum
{
    CMD_DUMMY = 0,
    CMD_GETREMOTEPOINTER,
    CMD_GETREMOTEVERSION,

    CMD_NETEVENTSYSTEMI_TARGETOBJECTCOMMAND,
    CMD_NETEVENTSYSTEMI_INIT,
    CMD_NETEVENTSYSTEMI_RELEASE,
    CMD_NETEVENTSYSTEMI_UPDATE,
    CMD_NETEVENTSYSTEMI_SETMEDIAPATH,
    CMD_NETEVENTSYSTEMI_SETPLUGINPATH,
    CMD_NETEVENTSYSTEMI_GETVERSION,
    CMD_NETEVENTSYSTEMI_LOAD,
    CMD_NETEVENTSYSTEMI_UNLOAD,
    CMD_NETEVENTSYSTEMI_GETGROUP,
    CMD_NETEVENTSYSTEMI_GETGROUPBYINDEX,
    CMD_NETEVENTSYSTEMI_GETCATEGORY,
    CMD_NETEVENTSYSTEMI_GETCATEGORYBYINDEX,
    CMD_NETEVENTSYSTEMI_GETSYSTEMOBJECT,
    CMD_NETEVENTSYSTEMI_GETEVENT,
    CMD_NETEVENTSYSTEMI_SET3DNUMLISTENERS,
    CMD_NETEVENTSYSTEMI_GET3DNUMLISTENERS,
    CMD_NETEVENTSYSTEMI_SET3DLISTENERATTRIBUTES,
    CMD_NETEVENTSYSTEMI_GET3DLISTENERATTRIBUTES,
    CMD_NETEVENTSYSTEMI_OPENFILE,
    CMD_NETEVENTSYSTEMI_CLOSEFILE,
    CMD_NETEVENTSYSTEMI_WRITEFILEDATA,
    CMD_NETEVENTSYSTEMI_SETLANGUAGE,

    START_CMD_NETEVENTCATEGORYI,
        CMD_NETEVENTCATEGORYI_GETINFO = START_CMD_NETEVENTCATEGORYI,
        CMD_NETEVENTCATEGORYI_GETCATEGORY,
        CMD_NETEVENTCATEGORYI_GETCATEGORYBYINDEX,
        CMD_NETEVENTCATEGORYI_GETPARAMETER,
        CMD_NETEVENTCATEGORYI_GETPARAMETERBYINDEX,
        CMD_NETEVENTCATEGORYI_SETVOLUME,
        CMD_NETEVENTCATEGORYI_GETVOLUME,
        CMD_NETEVENTCATEGORYI_SETPITCH,
        CMD_NETEVENTCATEGORYI_GETPITCH,
        CMD_NETEVENTCATEGORYI_SETPAUSED,
        CMD_NETEVENTCATEGORYI_GETPAUSED,
    END_CMD_NETEVENTCATEGORYI = CMD_NETEVENTCATEGORYI_GETPAUSED,

    CMD_NETEVENTGROUPI_LOADEVENTDATA,
    CMD_NETEVENTGROUPI_FREEEVENTDATA,
    CMD_NETEVENTGROUPI_GETINFO,
    CMD_NETEVENTGROUPI_GETGROUP,
    CMD_NETEVENTGROUPI_GETGROUPBYINDEX,
    CMD_NETEVENTGROUPI_GETEVENT,
    CMD_NETEVENTGROUPI_GETEVENTBYINDEX,

    START_CMD_NETEVENTI,
        CMD_NETEVENTI_START = START_CMD_NETEVENTI,
        CMD_NETEVENTI_STOP,
        CMD_NETEVENTI_GETINFO,
        CMD_NETEVENTI_GETPARAMETER,
        CMD_NETEVENTI_GETPARAMETERBYINDEX,
        CMD_NETEVENTI_GETPROPERTY,
        CMD_NETEVENTI_GETPROPERTYBYINDEX,
        CMD_NETEVENTI_GETCATEGORY,
        CMD_NETEVENTI_SETCALLBACK,
        CMD_NETEVENTI_SETVOLUME,
        CMD_NETEVENTI_GETVOLUME,
        CMD_NETEVENTI_SETPITCH,
        CMD_NETEVENTI_GETPITCH,
        CMD_NETEVENTI_SETPAUSED,
        CMD_NETEVENTI_GETPAUSED,
        CMD_NETEVENTI_SET3DATTRIBUTES,
        CMD_NETEVENTI_GET3DATTRIBUTES,
        CMD_NETEVENTI_GETSTATE,
        CMD_NETEVENTI_GETPARENTGROUP,
        CMD_NETEVENTI_SETPROPERTYBYINDEX,
        CMD_NETEVENTI_SETSPEAKERLEVELS,
        CMD_NETEVENTI_UPDATEENVELOPES,
        CMD_NETEVENTI_SETDOPPLERSCALE,
        CMD_NETEVENTI_SETREVERBWETLEVEL,
        CMD_NETEVENTI_SETSPEAKERSPREAD,
        CMD_NETEVENTI_SET3DPANLEVEL,
        CMD_NETEVENTI_SETCONESETTINGS,
        CMD_NETEVENTI_SETREVERBDRYLEVEL,
    END_CMD_NETEVENTI = CMD_NETEVENTI_SETREVERBDRYLEVEL,

    CMD_NETEVENTPARAMETERI_GETINFO,
    CMD_NETEVENTPARAMETERI_GETRANGE,
    CMD_NETEVENTPARAMETERI_SETVALUE,
    CMD_NETEVENTPARAMETERI_GETVALUE,

    START_CMD_NETEVENTSOUND,
        CMD_NETEVENTSOUND_SETVOLUME = START_CMD_NETEVENTSOUND,
    END_CMD_NETEVENTSOUND,

    START_CMD_NETEVENTREVERB,
        CMD_NETEVENTREVERB_SETPROPERTIES = START_CMD_NETEVENTREVERB,
    END_CMD_NETEVENTREVERB
};


/*
    Target stub declarations
*/
namespace FMOD
{
    extern FMOD_RESULT NetEventSystemI_targetObjectCommand(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_init(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_release(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_update(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_setMediaPath(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_setPluginPath(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getVersion(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_load(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_unload(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getGroup(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getGroupByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getCategory(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getCategoryByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getSystemObject(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getEvent(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_set3DNumListeners(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_get3DNumListeners(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_set3DListenerAttributes(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_get3DListenerAttributes(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_getRemotePointer(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_openFile(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_closeFile(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_writeFileData(void *rawcmd);
    extern FMOD_RESULT NetEventSystemI_setLanguage(void *rawcmd);

    extern FMOD_RESULT NetEventCategoryI_getInfo(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getCategory(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getCategoryByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getParameter(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getParameterByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_setVolume(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getVolume(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_setPitch(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getPitch(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_setPaused(void *rawcmd);
    extern FMOD_RESULT NetEventCategoryI_getPaused(void *rawcmd);

    extern FMOD_RESULT NetEventGroupI_loadEventData(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_freeEventData(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_getInfo(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_getGroup(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_getGroupByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_getEvent(void *rawcmd);
    extern FMOD_RESULT NetEventGroupI_getEventByIndex(void *rawcmd);

    extern FMOD_RESULT NetEventI_start(void *rawcmd);
    extern FMOD_RESULT NetEventI_stop(void *rawcmd);
    extern FMOD_RESULT NetEventI_getInfo(void *rawcmd);
    extern FMOD_RESULT NetEventI_getParameter(void *rawcmd);
    extern FMOD_RESULT NetEventI_getParameterByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventI_getProperty(void *rawcmd);
    extern FMOD_RESULT NetEventI_getPropertyByIndex(void *rawcmd);
    extern FMOD_RESULT NetEventI_getCategory(void *rawcmd);
    extern FMOD_RESULT NetEventI_setCallback(void *rawcmd);
    extern FMOD_RESULT NetEventI_setVolume(void *rawcmd);
    extern FMOD_RESULT NetEventI_getVolume(void *rawcmd);
    extern FMOD_RESULT NetEventI_setPitch(void *rawcmd);
    extern FMOD_RESULT NetEventI_getPitch(void *rawcmd);
    extern FMOD_RESULT NetEventI_setPaused(void *rawcmd);
    extern FMOD_RESULT NetEventI_getPaused(void *rawcmd);
    extern FMOD_RESULT NetEventI_set3DAttributes(void *rawcmd);
    extern FMOD_RESULT NetEventI_get3DAttributes(void *rawcmd);
    extern FMOD_RESULT NetEventI_getState(void *rawcmd);
    extern FMOD_RESULT NetEventI_getParentGroup(void *rawcmd);
    extern FMOD_RESULT NetEventI_updateEnvelopes(void *rawcmd);

    extern FMOD_RESULT NetEventParameterI_getInfo(void *rawcmd);
    extern FMOD_RESULT NetEventParameterI_getRange(void *rawcmd);
    extern FMOD_RESULT NetEventParameterI_setValue(void *rawcmd);
    extern FMOD_RESULT NetEventParameterI_getValue(void *rawcmd);
}


#endif
