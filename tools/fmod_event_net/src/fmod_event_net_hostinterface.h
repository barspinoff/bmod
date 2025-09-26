/*
    fmod_event_net_hostinterface.h - Network event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_HOSTINTERFACE_H__
#define __FMOD_EVENT_NET_HOSTINTERFACE_H__

#ifndef __FMOD_EVENT_NET_H__
#include "fmod_event_net.h"
#endif
#ifndef __FMOD_EVENT_HPP__
#include "fmod_event.hpp"
#endif

namespace FMOD
{
    class NetEventSystem;
    class NetEventCategory;
    class NetEventGroup;
    class NetEvent;
    class NetEventParameter;

    /*
        FMOD NetEventSystem API
    */

    FMOD_RESULT F_API EventNet_InitHost(const char *url, NetEventSystem **neteventsystem);
    FMOD_RESULT F_API EventNet_TargetGetEventSystemObject(EventSystem **eventsystem);

    class NetEventSystem
    {
        public :

        virtual FMOD_RESULT F_API init               (int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_OUTPUTTYPE platform, FMOD_EVENT_INITFLAGS eventflags) = 0;
        virtual FMOD_RESULT F_API release            () = 0;
        virtual FMOD_RESULT F_API update             () = 0;
        virtual FMOD_RESULT F_API setMediaPath       (const char *path) = 0;
        virtual FMOD_RESULT F_API setPluginPath      (const char *path) = 0;
        virtual FMOD_RESULT F_API getVersion         (unsigned int *version) = 0;
//        virtual FMOD_RESULT F_API getSystemObject    (System **system) = 0;

        virtual FMOD_RESULT F_API load               (const char *filename, FMOD_EVENT_LOADINFO *loadinfo) = 0;
        virtual FMOD_RESULT F_API unload             () = 0;

//        virtual FMOD_RESULT F_API getGroup           (const char *name, FMOD_EVENT_MODE eventmode, NetEventGroup **group) = 0;
//        virtual FMOD_RESULT F_API getGroupByIndex    (int index,        FMOD_EVENT_MODE eventmode, NetEventGroup **group) = 0;
//        virtual FMOD_RESULT F_API getCategory        (const char *name, NetEventCategory **category) = 0;
//        virtual FMOD_RESULT F_API getCategoryByIndex (int index,        NetEventCategory **category) = 0;
        virtual FMOD_RESULT F_API getEvent           (const char *name, FMOD_EVENT_MODE mode, NetEvent **event) = 0;

        virtual FMOD_RESULT F_API set3DNumListeners  (int numlisteners) = 0;
        virtual FMOD_RESULT F_API get3DNumListeners  (int *numlisteners) = 0;
        virtual FMOD_RESULT F_API set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up) = 0;
        virtual FMOD_RESULT F_API get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up) = 0;
    };


    class NetEventGroup
    {
        public :

        virtual FMOD_RESULT F_API loadEventData      (FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE eventmode) = 0;
        virtual FMOD_RESULT F_API freeEventData      () = 0;
        virtual FMOD_RESULT F_API getInfo            (int *index, char **name) = 0;
        virtual FMOD_RESULT F_API getGroup           (const char *name, FMOD_EVENT_MODE eventmode, NetEventGroup **group) = 0;
        virtual FMOD_RESULT F_API getGroupByIndex    (int index,        FMOD_EVENT_MODE eventmode, NetEventGroup **group) = 0;
        virtual FMOD_RESULT F_API getEvent           (const char *name, FMOD_EVENT_MODE eventmode, NetEvent **event) = 0;
        virtual FMOD_RESULT F_API getEventByIndex    (int index,        FMOD_EVENT_MODE eventmode, NetEvent **event) = 0;
    };


    class NetEventCategory
    {
        public :

        virtual FMOD_RESULT F_API getInfo            (int *index, char **name) = 0;
        virtual FMOD_RESULT F_API getCategory        (const char *name, NetEventCategory **category) = 0;
        virtual FMOD_RESULT F_API getCategoryByIndex (int index,        NetEventCategory **category) = 0;
        virtual FMOD_RESULT F_API getParameter       (const char *name, NetEventParameter **parameter) = 0;
        virtual FMOD_RESULT F_API getParameterByIndex(int index,        NetEventParameter **parameter) = 0;
        virtual FMOD_RESULT F_API getVolume          (float *volume) = 0;
        virtual FMOD_RESULT F_API setVolume          (float volume) = 0;
        virtual FMOD_RESULT F_API getPitch           (float *pitch) = 0;
        virtual FMOD_RESULT F_API setPitch           (float pitch) = 0;
        virtual FMOD_RESULT F_API getPaused          (bool *paused) = 0;
        virtual FMOD_RESULT F_API setPaused          (bool paused) = 0;
    };


    class NetEvent
    {
        public :

        virtual FMOD_RESULT F_API start              () = 0;
        virtual FMOD_RESULT F_API stop               (bool immediate) = 0;
        virtual FMOD_RESULT F_API getInfo            (int *index, char **name, char ***soundbanknames) = 0;
        virtual FMOD_RESULT F_API getParameter       (const char *name, NetEventParameter **parameter) = 0;
        virtual FMOD_RESULT F_API getParameterByIndex(int index, NetEventParameter **parameter) = 0;
        virtual FMOD_RESULT F_API getProperty        (const char *propertyname, void *value, bool this_instance) = 0;
        virtual FMOD_RESULT F_API getPropertyByIndex (int propertyindex, void *value, bool this_instance) = 0;
        virtual FMOD_RESULT F_API getCategory        (NetEventCategory **category) = 0;
        virtual FMOD_RESULT F_API setCallback        (FMOD_EVENT_CALLBACK callback, void *userdata) = 0;

        virtual FMOD_RESULT F_API setVolume          (float volume) = 0;
        virtual FMOD_RESULT F_API getVolume          (float *volume) = 0;
        virtual FMOD_RESULT F_API setPitch           (float pitch) = 0;
        virtual FMOD_RESULT F_API getPitch           (float *pitch) = 0;
        virtual FMOD_RESULT F_API setPaused          (bool paused) = 0;
        virtual FMOD_RESULT F_API getPaused          (bool *paused) = 0;
        virtual FMOD_RESULT F_API set3DAttributes    (const FMOD_VECTOR *pos, const FMOD_VECTOR *vel) = 0;
        virtual FMOD_RESULT F_API get3DAttributes    (FMOD_VECTOR *pos, FMOD_VECTOR *vel) = 0;
        virtual FMOD_RESULT F_API getState           (FMOD_EVENT_STATE *state) = 0;

        virtual FMOD_RESULT F_API getParentGroup     (NetEventGroup **group) = 0;
    };


    class NetEventParameter
    {
        public :

        virtual FMOD_RESULT F_API getInfo            (int *index, char **name) = 0;
        virtual FMOD_RESULT F_API getRange           (float *rangemin, float *rangemax) = 0;
        virtual FMOD_RESULT F_API setValue           (float value) = 0;
        virtual FMOD_RESULT F_API getValue           (float *value) = 0;
    };
}


#endif
