/*
    fmod_event_net_cmd.cpp - Network command definitions
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#include "fmod_event_net_cmd.h"


/*
    Command function table
*/
EventNetCmdFuncEntry EventNetCmdFunctionTable[] =
{
    { CMD_NETEVENTSYSTEMI_TARGETOBJECTCOMMAND, FMOD::NetEventSystemI_targetObjectCommand },
    { CMD_NETEVENTSYSTEMI_INIT, FMOD::NetEventSystemI_init },
    { CMD_NETEVENTSYSTEMI_RELEASE, FMOD::NetEventSystemI_release },
    { CMD_NETEVENTSYSTEMI_UPDATE, FMOD::NetEventSystemI_update },
    { CMD_NETEVENTSYSTEMI_SETMEDIAPATH, FMOD::NetEventSystemI_setMediaPath },
    { CMD_NETEVENTSYSTEMI_SETPLUGINPATH, FMOD::NetEventSystemI_setPluginPath },
    { CMD_NETEVENTSYSTEMI_GETVERSION, FMOD::NetEventSystemI_getVersion },
//    { CMD_NETEVENTSYSTEMI_GETSYSTEMOBJECT, FMOD::NetEventSystemI_getSystemObject },
    { CMD_NETEVENTSYSTEMI_LOAD, FMOD::NetEventSystemI_load },
    { CMD_NETEVENTSYSTEMI_UNLOAD, FMOD::NetEventSystemI_unload },
//    { CMD_NETEVENTSYSTEMI_GETGROUP, FMOD::NetEventSystemI_getGroup },
//    { CMD_NETEVENTSYSTEMI_GETGROUPBYINDEX, FMOD::NetEventSystemI_getGroupByIndex },
//    { CMD_NETEVENTSYSTEMI_GETCATEGORY, FMOD::NetEventSystemI_getCategory },
//    { CMD_NETEVENTSYSTEMI_GETCATEGORYBYINDEX, FMOD::NetEventSystemI_getCategoryByIndex },
    { CMD_NETEVENTSYSTEMI_GETEVENT, FMOD::NetEventSystemI_getEvent },
    { CMD_NETEVENTSYSTEMI_SET3DNUMLISTENERS, FMOD::NetEventSystemI_set3DNumListeners },
    { CMD_NETEVENTSYSTEMI_GET3DNUMLISTENERS, FMOD::NetEventSystemI_get3DNumListeners },
    { CMD_NETEVENTSYSTEMI_SET3DLISTENERATTRIBUTES, FMOD::NetEventSystemI_set3DListenerAttributes },
    { CMD_NETEVENTSYSTEMI_GET3DLISTENERATTRIBUTES, FMOD::NetEventSystemI_get3DListenerAttributes },
    { CMD_NETEVENTSYSTEMI_OPENFILE, FMOD::NetEventSystemI_openFile },
    { CMD_NETEVENTSYSTEMI_CLOSEFILE, FMOD::NetEventSystemI_closeFile },
    { CMD_NETEVENTSYSTEMI_WRITEFILEDATA, FMOD::NetEventSystemI_writeFileData },
    { CMD_NETEVENTSYSTEMI_SETLANGUAGE, FMOD::NetEventSystemI_setLanguage },

    { CMD_NETEVENTCATEGORYI_GETINFO, FMOD::NetEventCategoryI_getInfo },
    { CMD_NETEVENTCATEGORYI_GETCATEGORY, FMOD::NetEventCategoryI_getCategory },
    { CMD_NETEVENTCATEGORYI_GETCATEGORYBYINDEX, FMOD::NetEventCategoryI_getCategoryByIndex },
    { CMD_NETEVENTCATEGORYI_GETPARAMETER, FMOD::NetEventCategoryI_getParameterByIndex },
    { CMD_NETEVENTCATEGORYI_SETVOLUME, FMOD::NetEventCategoryI_setVolume },
    { CMD_NETEVENTCATEGORYI_GETVOLUME, FMOD::NetEventCategoryI_getVolume },
    { CMD_NETEVENTCATEGORYI_SETPITCH, FMOD::NetEventCategoryI_setPitch },
    { CMD_NETEVENTCATEGORYI_GETPITCH, FMOD::NetEventCategoryI_getPitch },
    { CMD_NETEVENTCATEGORYI_SETPAUSED, FMOD::NetEventCategoryI_setPaused },
    { CMD_NETEVENTCATEGORYI_GETPAUSED, FMOD::NetEventCategoryI_getPaused },

    { CMD_NETEVENTGROUPI_LOADEVENTDATA, FMOD::NetEventGroupI_loadEventData },
    { CMD_NETEVENTGROUPI_FREEEVENTDATA, FMOD::NetEventGroupI_freeEventData },
    { CMD_NETEVENTGROUPI_GETINFO, FMOD::NetEventGroupI_getInfo },
    { CMD_NETEVENTGROUPI_GETGROUP, FMOD::NetEventGroupI_getGroup },
    { CMD_NETEVENTGROUPI_GETGROUPBYINDEX, FMOD::NetEventGroupI_getGroupByIndex },
    { CMD_NETEVENTGROUPI_GETEVENT, FMOD::NetEventGroupI_getEvent },
    { CMD_NETEVENTGROUPI_GETEVENTBYINDEX, FMOD::NetEventGroupI_getEventByIndex },

    { CMD_NETEVENTI_START, FMOD::NetEventI_start },
    { CMD_NETEVENTI_STOP, FMOD::NetEventI_stop },
    { CMD_NETEVENTI_GETINFO, FMOD::NetEventI_getInfo },
    { CMD_NETEVENTI_GETPARAMETER, FMOD::NetEventI_getParameter },
    { CMD_NETEVENTI_GETPARAMETERBYINDEX, FMOD::NetEventI_getParameterByIndex },
    { CMD_NETEVENTI_GETPROPERTY, FMOD::NetEventI_getProperty },
    { CMD_NETEVENTI_GETPROPERTYBYINDEX, FMOD::NetEventI_getPropertyByIndex },
    { CMD_NETEVENTI_GETCATEGORY, FMOD::NetEventI_getCategory},
    { CMD_NETEVENTI_SETCALLBACK, FMOD::NetEventI_setCallback },
    { CMD_NETEVENTI_SETVOLUME, FMOD::NetEventI_setVolume },
    { CMD_NETEVENTI_GETVOLUME, FMOD::NetEventI_getVolume },
    { CMD_NETEVENTI_SETPITCH, FMOD::NetEventI_setPitch },
    { CMD_NETEVENTI_GETPITCH, FMOD::NetEventI_getPitch },
    { CMD_NETEVENTI_SETPAUSED, FMOD::NetEventI_setPaused },
    { CMD_NETEVENTI_GETPAUSED, FMOD::NetEventI_getPaused },
    { CMD_NETEVENTI_SET3DATTRIBUTES, FMOD::NetEventI_set3DAttributes },
    { CMD_NETEVENTI_GET3DATTRIBUTES, FMOD::NetEventI_get3DAttributes },
    { CMD_NETEVENTI_GETSTATE, FMOD::NetEventI_getState },
    { CMD_NETEVENTI_GETPARENTGROUP, FMOD::NetEventI_getParentGroup },
    { CMD_NETEVENTI_UPDATEENVELOPES, FMOD::NetEventI_updateEnvelopes },

    { CMD_NETEVENTPARAMETERI_GETINFO,  FMOD::NetEventParameterI_getInfo },
    { CMD_NETEVENTPARAMETERI_GETRANGE, FMOD::NetEventParameterI_getRange },
    { CMD_NETEVENTPARAMETERI_SETVALUE, FMOD::NetEventParameterI_setValue },
    { CMD_NETEVENTPARAMETERI_GETVALUE, FMOD::NetEventParameterI_getValue },

    { -1, 0 }
};
