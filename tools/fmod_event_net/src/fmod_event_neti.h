/*
    fmod_event_neti.h - Network event classes implementation
    Copyright (c), Firelight Technologies Pty, Ltd. 2005-2007.
*/

#ifndef __FMOD_EVENT_NETI_H__
#define __FMOD_EVENT_NETI_H__

#ifndef __FMOD_EVENT_NET_HOSTINTERFACE_H__
#include "fmod_event_net_hostinterface.h"
#endif
#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif

const unsigned int   FMOD_EVENT_NET_SUPPORTEDVERSION  = 0x00010602;     // The oldest remote version we support
const unsigned short FMOD_EVENT_NET_TARGETPORT        = 17997;
const int            FMOD_EVENT_NET_CMDRETURN_TIMEOUT = 30000;


namespace FMOD
{
    class EventNetHost;
    class EventNetTarget;
    class NetEventSystemI;
    class NetEventGroupI;
    class NetEvent;
    class NetEventParameter;
    class NetEventI;
    class NetEventParameterI;
    class NetEventCategoryI;

    class NetEventParameterI : public NetEventParameter, public LinkedListNode
    {
        public :

        FMOD_UINT64       mRemoteThis;
        int               mIndex;
        char             *mName;
        float             mValue;

        NetEventParameterI(FMOD_UINT64 eventparameter = 0);

        FMOD_RESULT       releaseInternal    ();

        FMOD_RESULT F_API getInfo            (int *index, char **name);
        FMOD_RESULT F_API getRange           (float *rangemin, float *rangemax);
        FMOD_RESULT F_API setValue           (float value);
        FMOD_RESULT F_API getValue           (float *value);
    };


    class NetEventI : public NetEvent, public LinkedListNode
    {
        private :

        NetEventParameterI *findParameter(const char *name, EventParameter *remotethis);
        NetEventCategoryI  *findCategory (const char *name, EventCategory *remotethis);


        public :

        FMOD_UINT64       mRemoteThis;
        int               mIndex;
        char             *mName;
        LinkedListNode    mEventParameterHead;
        LinkedListNode    mEventCategoryHead;   // Note : Could be a problem - this is a completely seperate copy of
                                                //        EventCategory to the ones in EventSystem - careful local data!

        NetEventI(FMOD_UINT64 event = 0);

        FMOD_RESULT       releaseInternal();
        FMOD_RESULT       updateEnvelopes    (void *param);

        FMOD_RESULT F_API start              ();
        FMOD_RESULT F_API stop               (bool immediate);
        FMOD_RESULT F_API getInfo            (int *index, char **name, char ***soundbanknames);
        FMOD_RESULT F_API getParameter       (const char *name, NetEventParameter **parameter);
        FMOD_RESULT F_API getParameterByIndex(int index, NetEventParameter **parameter);
        FMOD_RESULT F_API getProperty        (const char *propertyname, void *value, bool this_instance);
        FMOD_RESULT       setPropertyByIndex (int propertyindex, void *value, bool this_instance);
        FMOD_RESULT F_API getPropertyByIndex (int propertyindex, void *value, bool this_instance);
        FMOD_RESULT F_API getCategory        (NetEventCategory **category);
        FMOD_RESULT F_API setCallback        (FMOD_EVENT_CALLBACK callback, void *userdata);

        FMOD_RESULT F_API setVolume          (float volume);
        FMOD_RESULT F_API getVolume          (float *volume);
        FMOD_RESULT F_API setPitch           (float pitch);
        FMOD_RESULT F_API getPitch           (float *pitch);
        FMOD_RESULT F_API setPaused          (bool paused);
        FMOD_RESULT F_API getPaused          (bool *paused);
        FMOD_RESULT F_API set3DAttributes    (const FMOD_VECTOR *pos, const FMOD_VECTOR *vel);
        FMOD_RESULT F_API get3DAttributes    (FMOD_VECTOR *pos, FMOD_VECTOR *vel);
        FMOD_RESULT F_API getState           (FMOD_EVENT_STATE *state);

        FMOD_RESULT F_API getParentGroup     (NetEventGroup **group);
    };


    class NetEventGroupI : public NetEventGroup, public LinkedListNode
    {
        private :

        NetEventGroupI   *findGroup          (const char *name, EventGroup *remotethis);
        NetEventI        *findEvent          (const char *name, Event *remotethis);


        public :

        FMOD_UINT64       mRemoteThis;
        int               mIndex;
        char             *mName;
        LinkedListNode    mEventGroupHead;
        LinkedListNode    mEventHead;

        NetEventGroupI(FMOD_UINT64 eventgroup = 0);

        FMOD_RESULT       releaseInternal();

        FMOD_RESULT F_API loadEventData      (FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode);
        FMOD_RESULT F_API freeEventData      ();
        FMOD_RESULT F_API getInfo            (int *index, char **name);
        FMOD_RESULT F_API getGroup           (const char *name, FMOD_EVENT_MODE eventmode, NetEventGroup **group);
        FMOD_RESULT F_API getGroupByIndex    (int index,        FMOD_EVENT_MODE eventmode, NetEventGroup **group);
        FMOD_RESULT F_API getEvent           (const char *name, FMOD_EVENT_MODE eventmode, NetEvent **event);
        FMOD_RESULT F_API getEventByIndex    (int index,        FMOD_EVENT_MODE eventmode, NetEvent **event);
    };


    class NetEventCategoryI : public NetEventCategory, public LinkedListNode
    {
        private :

        NetEventCategoryI *findCategory      (const char *name, EventCategory *remotethis);
        NetEventParameterI *findParameter    (const char *name, EventParameter *remotethis);


        public :

        FMOD_UINT64       mRemoteThis;
        int               mIndex;
        char             *mName;
        LinkedListNode    mEventCategoryHead;
        LinkedListNode    mEventParameterHead;

        NetEventCategoryI(FMOD_UINT64 eventcategory = 0);

        FMOD_RESULT       releaseInternal();

        FMOD_RESULT F_API getInfo            (int *index, char **name);
        FMOD_RESULT F_API getCategory        (const char *name, NetEventCategory **category);
        FMOD_RESULT F_API getCategoryByIndex (int index,        NetEventCategory **category);
        FMOD_RESULT F_API getParameter       (const char *name, NetEventParameter **parameter);
        FMOD_RESULT F_API getParameterByIndex(int index,        NetEventParameter **parameter);
        FMOD_RESULT F_API setVolume          (float volume);
        FMOD_RESULT F_API getVolume          (float *volume);
        FMOD_RESULT F_API setPitch           (float pitch);
        FMOD_RESULT F_API getPitch           (float *pitch);
        FMOD_RESULT F_API setPaused          (bool paused);
        FMOD_RESULT F_API getPaused          (bool *paused);
    };


    class NetEventSystemI : public NetEventSystem
    {
        private :

        unsigned int       m_flags;

        NetEventGroupI    *findGroup         (const char *name, EventGroup *remotethis);
        NetEventCategoryI *findCategory      (const char *name, EventCategory *remotethis);


        public :

        FMOD_UINT64       mRemoteThis;
        LinkedListNode    mEventGroupHead;
        LinkedListNode    mEventCategoryHead;

        NetEventSystemI();

        FMOD_RESULT       releaseInternal    ();
        FMOD_RESULT       targetObjectCommand(char *name, int command, int paramlen, void *param, bool waitforreply);
        unsigned int      getFlags           () { return m_flags; }
        void              setFlags           (unsigned int flags) { m_flags = flags; }

        FMOD_RESULT F_API init               (int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_OUTPUTTYPE platform, FMOD_EVENT_INITFLAGS eventflags);
        FMOD_RESULT F_API release            ();
        FMOD_RESULT F_API update             ();
        FMOD_RESULT F_API setMediaPath       (const char *path);
        FMOD_RESULT F_API setPluginPath      (const char *path);
        FMOD_RESULT F_API getVersion         (unsigned int *version);
//        FMOD_RESULT F_API getInfo            (EVENT_SYSTEMINFO *info);
//        FMOD_RESULT F_API getSystemObject    (System **system);

        FMOD_RESULT F_API load               (const char *filename, FMOD_EVENT_LOADINFO *loadinfo);
        FMOD_RESULT F_API unload             ();

//        FMOD_RESULT F_API getProject         (const char *name, NetEventProject **project);
//        FMOD_RESULT F_API getProjectByIndex  (int index,        NetEventProject **project);
//        FMOD_RESULT F_API getNumProjects     (int *numprojects);
//        FMOD_RESULT F_API getCategory        (const char *name, NetEventCategory **category);
//        FMOD_RESULT F_API getCategoryByIndex (int index,        NetEventCategory **category);
//        FMOD_RESULT F_API getNumCategories   (int *numcategories);
//        FMOD_RESULT F_API getReverb          (const char *name, NetEventReverb **reverb);
//        FMOD_RESULT F_API getReverbByIndex   (const int index,  NetEventReverb **reverb);
//        FMOD_RESULT F_API getNumReverbs      (int *numreverbs);
//        FMOD_RESULT F_API getGroup           (const char *name, bool cacheevents, NetEventGroup **group);
        FMOD_RESULT F_API getEvent           (const char *name, FMOD_EVENT_MODE mode, NetEvent **event);

        FMOD_RESULT F_API set3DNumListeners  (int numlisteners);
        FMOD_RESULT F_API get3DNumListeners  (int *numlisteners);
        FMOD_RESULT F_API set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up);
        FMOD_RESULT F_API get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up);

        FMOD_RESULT F_API getRemotePointer   (EventSystem **eventsystem);
        FMOD_RESULT F_API openFile           (char *filename);
        FMOD_RESULT F_API closeFile          (char *filename);
        FMOD_RESULT F_API writeFileData      (char *buffer, int buffersize);
        FMOD_RESULT F_API setLanguage        (const char *language);
    };


    extern EventNetHost   *gEventNetHost;
    extern EventNetTarget *gEventNetTarget;
}


#endif
