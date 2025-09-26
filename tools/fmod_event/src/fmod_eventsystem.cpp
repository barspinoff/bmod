/*
    AJS Note: This file is NOT generated! You need to update it manually.
*/

#include "fmod_settings.h"
#include "fmod_eventsystemi.h"

namespace FMOD
{


FMOD_RESULT F_API EventSystem::init(int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_EVENT_INITFLAGS eventflags)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->init(maxchannels, flags, extradriverdata, eventflags);
    }
}


FMOD_RESULT F_API EventSystem::release()
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->release();
    }
}



FMOD_RESULT F_API EventSystem::update()
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->update();
    }
}



FMOD_RESULT F_API EventSystem::setMediaPath(const char *path)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setMediaPath(path);
    }
}



FMOD_RESULT F_API EventSystem::setPluginPath(const char *path)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setPluginPath(path);
    }
}



FMOD_RESULT F_API EventSystem::getVersion(unsigned int *version)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getVersion(version);
    }
}



FMOD_RESULT F_API EventSystem::getInfo(FMOD_EVENT_SYSTEMINFO *info)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getInfo(info);
    }
}



FMOD_RESULT F_API EventSystem::getSystemObject(System **system)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getSystemObject(system);
    }
}



FMOD_RESULT F_API EventSystem::getMusicSystem(MusicSystem **musicsystem)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getMusicSystem(musicsystem);
    }
}


FMOD_RESULT F_API EventSystem::setLanguage(const char *language)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setLanguage(language);
    }
}


FMOD_RESULT F_API EventSystem::getLanguage(char *language)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getLanguage(language);
    }
}


FMOD_RESULT F_API EventSystem::registerDSP(FMOD_DSP_DESCRIPTION *description, unsigned int *handle)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->registerDSP(description, handle);
    }
}


FMOD_RESULT F_API EventSystem::load(const char *name_or_data, FMOD_EVENT_LOADINFO *loadinfo, EventProject **project)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->load(name_or_data, loadinfo, project);
    }
}



FMOD_RESULT F_API EventSystem::unload()
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->unload();
    }
}



                                            
FMOD_RESULT F_API EventSystem::getProject(const char *name, EventProject **project)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getProject(name, project);
    }
}



FMOD_RESULT F_API EventSystem::getProjectByIndex(int index, EventProject **project)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getProjectByIndex(index, project);
    }
}



FMOD_RESULT F_API EventSystem::getNumProjects(int *numprojects)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getNumProjects(numprojects);
    }
}



FMOD_RESULT F_API EventSystem::getCategory(const char *name, EventCategory **category)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getCategory(name, category);
    }
}



FMOD_RESULT F_API EventSystem::getCategoryByIndex(int index,        EventCategory **category)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getCategoryByIndex(index, category);
    }
}



FMOD_RESULT F_API EventSystem::getMusicCategory(EventCategory **category)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getMusicCategory(category);
    }
}



FMOD_RESULT F_API EventSystem::getNumCategories(int *numcategories)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getNumCategories(numcategories);
    }
}



FMOD_RESULT F_API EventSystem::getGroup(const char *name, bool cacheevents, EventGroup **group)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getGroup(name, cacheevents, group);
    }
}



FMOD_RESULT F_API EventSystem::getEvent(const char *name, FMOD_EVENT_MODE mode, Event **event)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getEvent(name, mode, event);
    }
}



FMOD_RESULT F_API EventSystem::getEventBySystemID(unsigned int systemid, FMOD_EVENT_MODE mode, Event **event)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getEventBySystemID(systemid, mode, event);
    }
}



FMOD_RESULT F_API EventSystem::getEventByGUID(const FMOD_GUID *guid, FMOD_EVENT_MODE mode, Event **event)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getEventByGUID(guid, mode, event);
    }
}



FMOD_RESULT F_API EventSystem::getEventByGUIDString(const char *guid, FMOD_EVENT_MODE mode, Event **event)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getEventByGUIDString(guid, mode, event);
    }
}



FMOD_RESULT F_API EventSystem::getNumEvents(int *numevents)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getNumEvents(numevents);
    }
}




FMOD_RESULT F_API EventSystem::setReverbProperties(const FMOD_REVERB_PROPERTIES *prop)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setReverbProperties(prop);
    }
}



FMOD_RESULT F_API EventSystem::getReverbProperties(FMOD_REVERB_PROPERTIES *prop)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getReverbProperties(prop);
    }
}




FMOD_RESULT F_API EventSystem::getReverbPreset(const char *name, FMOD_REVERB_PROPERTIES *prop, int *index)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getReverbPreset(name, prop, index);
    }
}



FMOD_RESULT F_API EventSystem::getReverbPresetByIndex(const int index,  FMOD_REVERB_PROPERTIES *prop, char **name)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getReverbPresetByIndex(index, prop, name);
    }
}



FMOD_RESULT F_API EventSystem::getNumReverbPresets(int *numpresets)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getNumReverbPresets(numpresets);
    }
}




FMOD_RESULT F_API EventSystem::createReverb(EventReverb **reverb)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->createReverb(reverb);
    }
}



FMOD_RESULT F_API EventSystem::setReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setReverbAmbientProperties(prop);
    }
}



FMOD_RESULT F_API EventSystem::getReverbAmbientProperties(FMOD_REVERB_PROPERTIES *prop)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getReverbAmbientProperties(prop);
    }
}


FMOD_RESULT F_API EventSystem::createEventQueue(EventQueue **queue)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->createEventQueue(queue);
    }
}


FMOD_RESULT F_API EventSystem::createEventQueueEntry(Event *event, EventQueueEntry **entry)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->createEventQueueEntry(event, entry);
    }
}


FMOD_RESULT F_API EventSystem::set3DNumListeners(int numlisteners)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->set3DNumListeners(numlisteners);
    }
}



FMOD_RESULT F_API EventSystem::get3DNumListeners(int *numlisteners)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->get3DNumListeners(numlisteners);
    }
}



FMOD_RESULT F_API EventSystem::set3DListenerAttributes(int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->set3DListenerAttributes(listener, pos, vel, forward, up);
    }
}



FMOD_RESULT F_API EventSystem::get3DListenerAttributes(int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->get3DListenerAttributes(listener, pos, vel, forward, up);
    }
}




FMOD_RESULT F_API EventSystem::setUserData(void *userdata)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->setUserData(userdata);
    }
}



FMOD_RESULT F_API EventSystem::getUserData(void **userdata)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getUserData(userdata);
    }
}




FMOD_RESULT F_API EventSystem::preloadFSB(const char *filename, int streaminstance, Sound *sound, bool unloadprevious)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->preloadFSB(filename, streaminstance, sound, unloadprevious);
    }
}



FMOD_RESULT F_API EventSystem::unloadFSB(const char *filename, int streaminstance)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->unloadFSB(filename, streaminstance);
    }
}

FMOD_RESULT F_API EventSystem::getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD_RESULT result;
    EventSystemI *eventsystemi;

    result = EventSystemI::validate(this, &eventsystemi);
    if (result != FMOD_OK)
    {
        return result;
    }
    else
    {
        return eventsystemi->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
    }
}

}

