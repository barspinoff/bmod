/*$ preserve start $*/

#include "fmod_event.h"
#include "fmod_event.hpp"
#include "fmod_eventi.h"

/*
[API]
[
	[DESCRIPTION]
    Factory function to create an EventSystem object.  This must be called to create an FMOD System object before you can do anything else.<br>
    Use this function to create 1, or multiple instances of FMOD System objects.

	[PARAMETERS]
    'eventsystem'    Address of a pointer that receives the new FMOD EventSystem object.
 
	[RETURN_VALUE]

	[REMARKS]
    Use EventSystem::release to free an eventsystem object.<br>
    <br>
    It is generally recommended to only create one system object.  Creating more than one can lead to excess cpu usage as it will spawn extra software mixer threads.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Create(FMOD_EVENTSYSTEM **eventsystem)
{
    return FMOD::EventSystem_CreateInternal((FMOD::EventSystem **)eventsystem);
}


/*$ preserve end $*/
/*
[API]
[
	[DESCRIPTION]
    Initializes the event system object, FMOD system object and the sound device.  This has to be called at the start of the user's program.<br>
    <b>You must create an event system object with EventSystem_Create.</b>

	[PARAMETERS]
    'maxchannels'           The maximum number of channels to be used in FMOD.  They are also called 'virtual channels' as you can play as many of these as you want, even if you only have a small number of hardware or software voices.  See remarks for more.
    'flags'                 See FMOD_INITFLAGS.  This can be a selection of flags bitwise OR'ed together to change the behaviour of FMOD at initialization time.
    'extradriverdata'       Driver specific data that can be passed to the output plugin.  For example the filename for the wav writer plugin.  See FMOD_OUTPUTTYPE for what each output mode might take here.  Optional.  Specify 0 to ignore.
 
	[RETURN_VALUE]

	[REMARKS]
    See FMOD Ex documentation for details on FMOD_INITFLAGS etc.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EventSystem_Create
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Init(FMOD_EVENTSYSTEM *eventsystem, int maxchannels, FMOD_INITFLAGS flags, void *extradriverdata, FMOD_EVENT_INITFLAGS eventflags)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->init(maxchannels, flags, extradriverdata, eventflags);
}


/*
[API]
[
	[DESCRIPTION]
    Closes and frees an event system object.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    This will free the event system object and everything created under it.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EventSystem_Create
    EventSystem::init
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Release(FMOD_EVENTSYSTEM *eventsystem)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->release();
}


/*
[API]
[
	[DESCRIPTION]
    Updates the event system. This should be called once per 'game' tick, or once per frame in your application.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::init
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Update(FMOD_EVENTSYSTEM *eventsystem)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->update();
}


/*
[API]
[
	[DESCRIPTION]
    Specify a base search path for media files so they can be placed somewhere other than the directory of the main executable.

	[PARAMETERS]
    'path'      A character string containing a correctly formatted path to load media files from. NOTE: Must contain a trailing slash/backslash if filesystem requires it!
 
	[RETURN_VALUE]

	[REMARKS]
    FMOD used to add a slash/backslash seperator between the path provided here and the files that it needed to load. This caused inconsistent and inflexible 
    behaviour so this function has been changed to expect a path that already contains a trailing slash/backslash. FMOD will no longer add any slash/backslash 
    seperators between the path specified here and the files that it needs to load. This allows the user to provide the correct seperator for the filesystem 
    in use - which may actually be the user's own filesystem which may or may not use a seperator at all.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::load
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetMediaPath(FMOD_EVENTSYSTEM *eventsystem, const char *path)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setMediaPath(path);
}


/*
[API]
[
	[DESCRIPTION]
    Specify a base search path for plugins so they can be placed somewhere other than the directory of the main executable.

	[PARAMETERS]
    'path'      A character string containing a correctly formatted path to load plugins from. You can specify 0 or NULL to tell FMOD not to load any plugins.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::load
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetPluginPath(FMOD_EVENTSYSTEM *eventsystem, const char *path)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setPluginPath(path);
}


/*
[API]
[
	[DESCRIPTION]
    Returns the current version of the event system being used.

	[PARAMETERS]
    'version'   Address of a variable that receives the current event system version.
 
	[RETURN_VALUE]

	[REMARKS]
    The version is a 32bit hexadecimal value formated as 16:8:8, with the upper 16bits being the major version, the middle 8bits being the minor version and the bottom 8bits being the development version.  For example a value of 00010106h is equal to 1.01.06.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::init
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetVersion(FMOD_EVENTSYSTEM *eventsystem, unsigned int *version)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getVersion(version);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves information about the event system.

	[PARAMETERS]
    'info'      Address of an FMOD_EVENT_SYSTEMINFO structure to receive event system information.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENT_SYSTEMINFO
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetInfo(FMOD_EVENTSYSTEM *eventsystem, FMOD_EVENT_SYSTEMINFO *info)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getInfo(info);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the event system's internal FMOD::System object for the low level FMOD Ex API.

	[PARAMETERS]
    'system'      Address of a pointer to receive the FMOD::System pointer.
 
	[RETURN_VALUE]

	[REMARKS]
    <br>Note!  This should generally not be used unless you are trying to add features that the sound designer cannot provide!<br>
    The aim of this API is to give the sound designer the control over the sound behaviour.  If there are things missing from the EventSystem API that could be included contact FMOD support at support@fmod.org and it will be considered for addition.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetSystemObject(FMOD_EVENTSYSTEM *eventsystem, FMOD_SYSTEM **system)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getSystemObject((FMOD::System **)system);
}


/*
[API]
[
    [DESCRIPTION]

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetMusicSystem(FMOD_EVENTSYSTEM *eventsystem, FMOD_MUSICSYSTEM **musicsystem)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getMusicSystem((FMOD::MusicSystem **)musicsystem);
}


/*
[API]
[
    [DESCRIPTION]
    Globally sets the requested language for future loading of wave banks, where multiple languages are supported.  FEV files that are loaded from this point on will load the banks that match with the selected language.

    [PARAMETERS]
    'language'      A string containing the requested language.  

    [RETURN_VALUE]

    [REMARKS]
    This function can be called after EventSystem::load.  If a current language related bank is loaded, then EventGroup::freeEventData needs to be called to unload it, followed by a call to this function then EventGroup::loadEventData / EventGroup::getEvent will be needed.<br>
    There is no error checking on language strings passed in.  If the language does not exist then it will be ignored upon loading wave banks and the previous or default language will be used.<br>
    Upper or lower case is not important in this function, FMOD will match the string against the internally stored FEV language list without regard for case.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::getLanguage
    EventGroup::loadEventData
    EventGroup::freeEventData
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetLanguage(FMOD_EVENTSYSTEM *eventsystem, const char *language)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setLanguage(language);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the current language set by the user.

    [PARAMETERS]
    'language'      Address of a variable to receive the currently set language inside the event system.

    [RETURN_VALUE]

    [REMARKS]
    Note that the maximum string length that FMOD will write into is 256 bytes.  If you're not sure of the language string length, give this function a pointer to a buffer of at least 256 bytes.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::setLanguage
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetLanguage(FMOD_EVENTSYSTEM *eventsystem, char *language)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getLanguage(language);
}


/*
[API]
[
    [DESCRIPTION]
    Register a user-defined DSP effect for use with the EventSystem. This function allows you to register statically-linked DSP effects. Once registered, you can
    create instances of the DSP effect by using System::createDSPByPlugin.

    [PARAMETERS]
    'description'   Address of an FMOD_DSP_DESCRIPTION structure, containing information about the DSP effect.
    'handle'        Address of a variable to receive the plugin handle of the newly-registered DSP effect.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation Portable, PlayStation 3, Wii, iPhone, 3GS, NGP, Android

    [SEE_ALSO]
    FMOD_DSP_DESCRIPTION
    System::registerDSP
    System::createDSPByPlugin
    System::getNumPlugins
    System::getPluginInfo
]
*/
FMOD_RESULT F_API FMOD_EventSystem_RegisterDSP(FMOD_EVENTSYSTEM *eventsystem, FMOD_DSP_DESCRIPTION *description, unsigned int *handle)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->registerDSP(description, handle);
}


/*
[API]
[
	[DESCRIPTION]
    Loads an event file (.fev).

	[PARAMETERS]
    'name_or_data'          Filename of the event file to be loaded or pointer to memory block if FMOD_EVENT_LOADINFO is provided and has a non-zero "loadfrommemory_length" field.
    'loadinfo'              Pointer to an FMOD_EVENT_LOADINFO structure which lets the user provide extended information about loading the file.  Optional.  Specify 0 or NULL to ignore.
    'project'               Address of a variable to receive the specified project object.  Optional.  Specify 0 or NULL to ignore.
 
	[RETURN_VALUE]

	[REMARKS]
    Loading the event data file will not open any FSB files or allocate any memory for events.  This is done with EventGroup::loadEventData (to load FSB data) and EventProject::getGroup / EventProject::getGroupByIndex / EventGroup::getGroup / EventGroup::getGroupByIndex to allocate memory for the event instances so that they can be played.<br>
    To load a .fev file from memory, pass a pointer to the memory block in "name_or_data" and provide an FMOD_EVENT_LOADINFO structure with the "loadfrommemory_length" field set to the length of the memory block. The memory block can be freed immediately after this function returns.<br>
    <p>
    Note: Currently FMOD can only load one project that contains music data at a time. Music data is created whenever you do work in the music tab in FMOD Designer. FMOD_ERR_UNSUPPORTED will be returned if you try to load more than one project containing music data.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::setMediaPath
    EventGroup::loadEventData
    EventSystem::getProject
    EventSystem::getProjectByIndex
    EventSystem::unload
    EventGroup::getGroup
    EventGroup::getGroupByIndex 
    EventProject::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Load(FMOD_EVENTSYSTEM *eventsystem, const char *name_or_data, FMOD_EVENT_LOADINFO *loadinfo, FMOD_EVENTPROJECT **project)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->load(name_or_data, loadinfo, (FMOD::EventProject **)project);
}


/*
[API]
[
	[DESCRIPTION]
    Unloads all loaded event projects.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    This unloads <b>all</b> loaded projects. If you want to unload a single project, use EventProject::release.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::load
    EventProject::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Unload(FMOD_EVENTSYSTEM *eventsystem)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->unload();
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event project object by name.

	[PARAMETERS]
    'name'          The name of an event project within this event system.
    'project'       Address of a variable to receive the selected event project within this event system.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getProjectByIndex
    EventSystem::load
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetProject(FMOD_EVENTSYSTEM *eventsystem, const char *name, FMOD_EVENTPROJECT **project)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getProject(name, (FMOD::EventProject **)project);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event project object by index.

	[PARAMETERS]
    'index'         The index of an event project within this event system object.  Indices are 0 based.
    'project'       Address of a variable to receive the selected event project within this event system.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getProject
    EventSystem::getNumProjects
    EventSystem::load
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetProjectByIndex(FMOD_EVENTSYSTEM *eventsystem, int index, FMOD_EVENTPROJECT **project)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getProjectByIndex(index, (FMOD::EventProject **)project);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of event projects within the top level event system.

	[PARAMETERS]
    'numprojects'       Address of a variable to receive the number of event projects within the top level event system.

	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getProjectByIndex
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetNumProjects(FMOD_EVENTSYSTEM *eventsystem, int *numprojects)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getNumProjects(numprojects);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event category object by name.

	[PARAMETERS]
    'name'          The name of an event category within this event system.  Specify "master" to retrieve the master event category.
    'category'      Address of a variable to receive the selected event category within this event system.
 
	[RETURN_VALUE]

	[REMARKS]
    Sub-categories can be retrieved by specifying their full path relative to the master category e.g. "vehicles/cars/racers".<br>
    Note: Don't specify "master/vehicles/cars/racers", just use "vehicles/cars/racers".

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategoryByIndex
    EventSystem::getMusicCategory
    EventSystem::getNumCategories
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetCategory(FMOD_EVENTSYSTEM *eventsystem, const char *name, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getCategory(name, (FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event category object by index.

	[PARAMETERS]
    'index'         The index of an event category within this event system object.  Indices are 0 based.  Specify -1 to retrieve the master event category.
    'category'      Address of a variable to receive the selected event category within this event system.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategory
    EventSystem::getMusicCategory
    EventSystem::getNumCategories
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetCategoryByIndex(FMOD_EVENTSYSTEM *eventsystem, int index, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getCategoryByIndex(index, (FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the music event category.

	[PARAMETERS]
    'category'      Address of a variable to receive the music event category within this event system.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategory
    EventSystem::getCategoryByIndex
    EventSystem::getNumCategories
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetMusicCategory(FMOD_EVENTSYSTEM *eventsystem, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getMusicCategory((FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of categories for the event system.

	[PARAMETERS]
    'numcategories'        Address of a variable to receive the number of categories for this event system.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategoryByIndex
    EventSystem::getCategory
    EventSystem::getMusicCategory
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetNumCategories(FMOD_EVENTSYSTEM *eventsystem, int *numcategories)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getNumCategories(numcategories);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves an event group object by name.

	[PARAMETERS]
    'name'          The name of an event group that belongs to this event system. Note: name must include full path including project name and any event group names e.g. "myproject/group1/group2"
    'cacheevents'   If cacheevents is true then all event instances within this event group will be pre-allocated so that there are no memory allocs when getEvent is called.
    'group'         Address of a variable to receive the selected event group within this event system.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event group?</u><br>
    An event group is a "folder" that stores events or sub-folders.  With these folders a hierarchical tree can be built to store events in a more logical manner.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event group from another <b>event group</b>, so if this event group object was "<b>examples</b>" we could then get the event group "<b>filters</b>" with "<b>filters</b>" as the name parameter.<br>
    In this example "<b>filters</b>" is the only sub-group below "<b>examples</b>" so no other sub-groups are available here.<br>
    <br>
    <br>
    If the programmer does not know which sub-groups are available or which sub-group index matches which sub-group name, the sound designer tool can output a programmer report that lists the group's sub-groups with the appropriate names and indices listed alongside them.<br>
    The only benefit of retrieving an object by index is that it is slightly faster to do so than to retrieve it by name.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetGroup(FMOD_EVENTSYSTEM *eventsystem, const char *name, FMOD_BOOL cacheevents, FMOD_EVENTGROUP **group)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getGroup(name, cacheevents ? true : false, (FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event object by name.

	[PARAMETERS]
    'name'      The name of an event within this event system. Note: name must include full path including project name and any event group names e.g. "myproject/group1/group2/myevent"
    'mode'      If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive the selected event within this event system.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with "<b>echo</b>" as the name parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    <br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an invent handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>


    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getGroup
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetEvent(FMOD_EVENTSYSTEM *eventsystem, const char *name, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getEvent(name, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event object by system wide unique identifier.  All loaded events can be enumerated with this function and EventSystem::getNumEvents.

	[PARAMETERS]
    'uniqueid'  The 0 based index of an event within the whole event system. 
    'mode'         If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retrieval (events that can't be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive the selected event within this event system.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with "<b>echo</b>" as the name parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    <br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an invent handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getNumEvents
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetEventBySystemID(FMOD_EVENTSYSTEM *eventsystem, unsigned int systemid, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getEventBySystemID(systemid, mode, (FMOD::Event **)event);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve an event object by GUID.

    [PARAMETERS]
    'guid'      The GUID of the desired event.
    'mode'      If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retrieval (events that can't be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive a handle for the desired event.
 
	[RETURN_VALUE]

	[REMARKS]
    The GUID for an event can be found in the programmer report, in the project header file or in the event properties in FMOD Designer.
    It can also be retrieved using Event::getInfo by setting the guid member of the FMOD_EVENT_INFO structure.<br />
    <br />
    <b>Note:</b> This function will not work unless FMOD_EVENT_INIT_USE_GUIDS is passed to EventSystem::init.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getEventByGUIDString
    EventSystem::getEventBySystemID
    EventGroup::loadEventData
    Event::getInfo
    EventSystem::init
    FMOD_EVENT_INFO
    FMOD_EVENT_MODE
    FMOD_GUID
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetEventByGUID(FMOD_EVENTSYSTEM *eventsystem, const FMOD_GUID *guid, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getEventByGUID(guid, mode, (FMOD::Event **)event);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve an event object by GUID.

    [PARAMETERS]
    'guid'      The GUID of the desired event. See remarks for the format.
    'mode'      If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retrieval (events that can't be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive a handle for the desired event.
 
	[RETURN_VALUE]

	[REMARKS]
    The GUID for an event can be found in the programmer report, in the project header file or in the event properties in FMOD Designer.
    It can also be retrieved using Event::getInfo by setting the guid member of the FMOD_EVENT_INFO structure.<br />
    <br />
    <b>Note:</b> This function will not work unless FMOD_EVENT_INIT_USE_GUIDS is passed to EventSystem::init.
    <BR><BR>
    This function expects a GUID string formatted as "{11111111-2222-3333-4444-555555555555}",
    where the digits indicate the field number.
    <BR>    
    <table>
    <tr><td>Field</td><td>Hexadecimal Digits</td><td>Value</td></tr>
    <tr><td>1</td><td>8</td><td>The Data1 value of the GUID</td></tr>
    <tr><td>2</td><td>4</td><td>The Data2 value of the GUID</td></tr>
    <tr><td>3</td><td>4</td><td>The Data3 value of the GUID</td></tr>
    <tr><td>4</td><td>4</td><td>The initial two bytes of the Data4 value of the GUID</td></tr>
    <tr><td>5</td><td>12</td><td>The remaining six bytes of the Data4 value of the GUID</td></tr>
    </table>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getEventByGUID
    EventSystem::getEventBySystemID
    EventGroup::loadEventData
    Event::getInfo
    EventSystem::init
    FMOD_EVENT_INFO
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetEventByGUIDString(FMOD_EVENTSYSTEM *eventsystem, const char *guid, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getEventByGUIDString(guid, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Gets the total number of unique events loaded into the system at once, including those from different EventProjects.<br>
    Mainly used for enumeration of all events loaded into the system.  This can be done in conjunction with EventSystem::getEventBySystemID.

	[PARAMETERS]
    'numevents'      Pointer to a integer to retrieve the current number of unique events.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getEventBySystemID
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetNumEvents(FMOD_EVENTSYSTEM *eventsystem, int *numevents)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getNumEvents(numevents);
}


/*
[API]
[
    [DESCRIPTION]
    Sets parameters for the global reverb environment.<br>
	Reverb parameters can be set manually, or automatically using the pre-defined presets given in the fmod.h header.

    [PARAMETERS]
    'prop'	    Address of an FMOD_REVERB_PROPERTIES structure which defines the attributes for the reverb.

    [RETURN_VALUE]

    [REMARKS]
    EventSystem::getReverbPreset and EventSystem::getReverbPresetByIndex can be used to retrieve sound designer defined presets, or it can be set programatically.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_REVERB_PROPERTIES
    EventSystem::getReverbProperties
    Event::setReverbProperties
    Event::getReverbProperties
    EventSystem::getReverbPreset
    EventSystem::getReverbPresetByIndex
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetReverbProperties(FMOD_EVENTSYSTEM *eventsystem, const FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setReverbProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the current reverb environment.

    [PARAMETERS]
    'prop'     Address of a variable that receives the current reverb environment description.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::setReverbProperties
    Event::setReverbProperties
    Event::getReverbProperties
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetReverbProperties(FMOD_EVENTSYSTEM *eventsystem, FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getReverbProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves a reverb property structure containing a reverb preset created by the sound designer, by name.

    [PARAMETERS]
    'name'      The name of an event reverb within this event system.
    'prop'      Address of a variable to receive a FMOD_REVERB_PROPERTIES containing the desired reverb preset.
    'index'     Address of a variable to receive the index of the preset in the reverb list.  Optional.  This index is the index used in EventSystem::getReverbPresetByIndex.  Specify 0 or NULL to ignore. 

    [RETURN_VALUE]

    [REMARKS]
    Use the retrieved FMOD_REVERB_PROPERTIES structure to pass to EventSystem::setReverbProperties, EventSystem::setReverbAmbientProperties or EventReverb::setProperties.
    <br>
    Reverb presets can also be retrieved with EventSystem::getReverbPresetByIndex.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_REVERB_PROPERTIES
    EventSystem::getReverbPresetByIndex
    EventSystem::setReverbProperties
    EventSystem::setReverbAmbientProperties
    EventReverb::setProperties
    EventReverb::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetReverbPreset(FMOD_EVENTSYSTEM *eventsystem, const char *name, FMOD_REVERB_PROPERTIES *props, int *index)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getReverbPreset(name, props, index);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves a reverb property structure containing a reverb preset created by the sound designer, by index instead of name.

    [PARAMETERS]
    'index'         The index of an event reverb within this event system object.  Indices are 0 based.
    'prop'          Address of a variable to receive a FMOD_REVERB_PROPERTIES containing the desired reverb preset.
    'name'          Address of a variable to receive a pointer to the name of the preset.  Optional.  This index is the name used in EventSystem::getReverbPreset.  Specify 0 or NULL to ignore. 

    [RETURN_VALUE]
    Use the retrieved FMOD_REVERB_PROPERTIES structure to pass to EventSystem::setReverbProperties, EventSystem::setReverbAmbientProperties or EventReverb::setProperties.

    [REMARKS]
    All reverbs can be enumerated by using this function in conjunction with EventSystem::getNumReverbPresets.
    <br>
    Reverb presets can also be retrieved with EventSystem::getReverbPreset.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_REVERB_PROPERTIES
    EventSystem::getReverbPreset
    EventSystem::getNumReverbPresets
    EventReverb::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetReverbPresetByIndex(FMOD_EVENTSYSTEM *eventsystem, const int index, FMOD_REVERB_PROPERTIES *props, char **name)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getReverbPresetByIndex(index, props, name);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve the number of reverb presets defined by the sound designer.

    [PARAMETERS]
    'numreverbs'        Address of a variable to receive the number of reverb presets defined by the sound designer.

    [RETURN_VALUE]

    [REMARKS]
    Use this in conjunction with EventSystem::getReverbPresetByIndex to enumerate all sound designer specified reverb presets.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::getReverbPresetByIndex
    EventSystem::getReverbPreset
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetNumReverbPresets(FMOD_EVENTSYSTEM *eventsystem, int *numpresets)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getNumReverbPresets(numpresets);
}


/*
[API]
[
    [DESCRIPTION]
    Creates a 'virtual reverb' object.  This object reacts to 3d location and morphs the reverb environment based on how close it is to the reverb object's center.<br>
    Multiple reverb objects can be created to achieve a multi-reverb environment.

    [PARAMETERS]
    'eventreverb'    Address of a pointer to a Reverb object to receive the newly created virtual reverb object.

    [RETURN_VALUE]

    [REMARKS]
    The 3D reverb object is a sphere having 3D attributes (position, minimum distance, maximum distance) and reverb properties.<br>
    The properties and 3D attributes of all reverb objects collectively determine, along with the listener's position, the settings of and input gains into a single 3D reverb DSP.<br>
    Please note that this only applies to software channels. When the listener is within the sphere of effect of one or more 3d reverbs, the listener's 3D reverb properties are
    a weighted combination of such 3d reverbs. When the listener is outside all of the reverbs, the 3D reverb setting is set to the default ambient reverb setting.<br>
    <br>
    Use EventSystem::setReverbAmbientProperties to set a 'background' default reverb environment.  This is a reverb that will be morphed to if the listener is not within any virtual reverb zones.<br>
    By default the ambient reverb is set to 'off'.
    <br>
    Creating multiple reverb objects does not impact performance.  These are 'virtual reverbs'.  There will still be only 1 physical reverb DSP running that just morphs between the different virtual reverbs.
    <br>
    EventSystem::setReverbProperties can still be used in conjunction with the 3d based virtual reverb system.  This allows 2d sounds to have reverb.  If this call is used at the same time virtual reverb objects are active, 2 physical reverb dsps will be used, incurring a small memory and cpu hit.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::setReverbAmbientProperties
    EventSystem::getReverbAmbientProperties
    EventSystem::setReverbProperties
    EventSystem::getReverbProperties
    EventReverb::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_CreateReverb(FMOD_EVENTSYSTEM *eventsystem, FMOD_EVENTREVERB **reverb)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->createReverb((FMOD::EventReverb **)reverb);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a 'background' default reverb environment for the virtual reverb system.  This is a reverb preset that will be morphed to if the listener is not within any virtual reverb zones.<br>
    By default the ambient reverb is set to 'off'.

    [PARAMETERS]
    'prop'      Address of a FMOD_REVERB_PROPERTIES structure containing the settings for the desired ambient reverb setting.

    [RETURN_VALUE]

    [REMARKS]
    There is one reverb DSP dedicated to providing a 3D reverb effect. This DSP's properties are a weighted sum of all the contributing virtual reverbs.<br>
    The default 3d reverb properties specify the reverb properties in the 3D volumes which has no virtual reverbs defined.<br>
    <br>
    EventSystem::getReverbPreset and EventSystem::getReverbPresetByIndex can be used to retrieve sound designer defined presets, or it can be set programatically.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_REVERB_PROPERTIES
    EventSystem::getReverbAmbientProperties
    EventSystem::createReverb
    EventSystem::getReverbPreset
    EventSystem::getReverbPresetByIndex
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetReverbAmbientProperties(FMOD_EVENTSYSTEM *eventsystem, FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setReverbAmbientProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the default reverb envrionment for the virtual reverb system.

    [PARAMETERS]
    'prop'      Address of a pointer to a FMOD_REVERB_PROPERTIES to receieve the settings for the current ambient reverb setting.

    [RETURN_VALUE]

    [REMARKS]
    By default the ambient reverb is set to 'off'.  This is the same as FMOD_REVERB_PRESET_OFF.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_REVERB_PROPERTIES
    EventSystem::setReverbAmbientProperties
    EventSystem::createReverb
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetReverbAmbientProperties(FMOD_EVENTSYSTEM *eventsystem, FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getReverbAmbientProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Create a new EventQueue object. EventQueue objects allow you to queue up multiple events and let FMOD play them back for you. They make it easy to do things like dyanimc dialog commentary, for instance.

    [PARAMETERS]
    'queue'         Address of a pointer that will receive a pointer to the newly created EventQueue object

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::createEventQueueEntry
    EventQueue::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_CreateEventQueue(FMOD_EVENTSYSTEM *eventsystem, FMOD_EVENTQUEUE **queue)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->createEventQueue((FMOD::EventQueue **)queue);
}


/*
[API]
[
    [DESCRIPTION]
    Create a new EventQueueEntry object for the specified Event.

    [PARAMETERS]
    'event'         The Event to create an EventQueueEntry for. NOTE: This Event must have been retrieved with the FMOD_EVENT_INFOONLY flag set
    'entry'         Address of a pointer that will receive a pointer to the newly created EventQueueEntry object

    [RETURN_VALUE]

    [REMARKS]
    The event that gets passed to this function must have been retrieved with the FMOD_EVENT_INFOONLY flag. When an event queue entry recahes the head of the queue, FMOD will get a real event instance using the FMOD_EVENT_INFOONLY handle.<br>
    NOTE: The event that gets passed to this function must be set up so that it ends naturally (i.e. without further programmer interaction) when played. Generally, this means that the event should be a "oneshot" event. If the event doesn't end naturally then the queue will get blocked.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::createEventQueue
    EventQueue::add
    EventQueueEntry::release
]
*/
FMOD_RESULT F_API FMOD_EventSystem_CreateEventQueueEntry(FMOD_EVENTSYSTEM *eventsystem, FMOD_EVENT *event, FMOD_EVENTQUEUEENTRY **entry)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->createEventQueueEntry((FMOD::Event *)event, (FMOD::EventQueueEntry **)entry);
}


/*
[API]
[
    [DESCRIPTION]
    Sets the number of 3D 'listeners' in the 3D sound scene.  This function is useful mainly for split-screen game purposes.

    [PARAMETERS]
    'numlisteners'      Number of listeners in the scene.  Valid values are from 1-4 inclusive.  Default = 1.

    [RETURN_VALUE]

    [REMARKS]
    If the number of listeners is set to more than 1, then panning and doppler are turned off.  All sound effects will be mono.<br>
    FMOD uses a 'closest sound to the listener' method to determine what should be heard in this case.<br>
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::get3DNumListeners
    EventSystem::set3DListenerAttributes
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Set3DNumListeners(FMOD_EVENTSYSTEM *eventsystem, int numlisteners)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->set3DNumListeners(numlisteners);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the number of 3D listeners.

    [PARAMETERS]
    'numlisteners'  Address of a variable that receives the current number of 3D listeners in the 3D scene.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::set3DNumListeners
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Get3DNumListeners(FMOD_EVENTSYSTEM *eventsystem, int *numlisteners)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->get3DNumListeners(numlisteners);
}


/*
[API]
[
    [DESCRIPTION]
	This updates the position, velocity and orientation of the specified 3D sound listener.

    [PARAMETERS]
    'listener'  Listener ID in a multi-listener environment.  Specify 0 if there is only 1 listener.
	'pos'       Address of a variable that receives the position of the listener in world space, measured in distance units.  You can specify 0 or NULL to not update the position.
	'vel'       Address of a variable that receives the velocity of the listener measured in distance units <b>per second</b>.  You can specify 0 or NULL to not update the velocity of the listener.
	'forward'   Address of a variable that receives the forwards orientation of the listener.  This vector must be of unit length and perpendicular to the up vector.    You can specify 0 or NULL to not update the forwards orientation of the listener.
	'up'        Address of a variable that receives the upwards orientation of the listener.  This vector must be of unit length and perpendicular to the forwards vector.    You can specify 0 or NULL to not update the upwards orientation of the listener.

    [RETURN_VALUE]

    [REMARKS]
	By default, FMOD uses a left-handed co-ordinate system.  This means +X is right, +Y is up, and +Z is forwards.<br>
    To change this to a right-handed coordinate system, use FMOD_INIT_3D_RIGHTHANDED. This means +X is right, +Y is up, and +Z is backwards or towards you.<br>
    <br>
	To map to another coordinate system, flip/negate and exchange these values.<br>
    <br>
	Orientation vectors are expected to be of UNIT length. This means the magnitude of the vector should be 1.0.<br>
    <br>
	A 'distance unit' is specified by the sound designer in the FMOD Designer tool.  By default this is set to meters which is a distance scale of 1.0. <br>
    <br>
	Always remember to use <b>units per second</b>, <i>not</i> units per frame as this is a common mistake and will make the doppler effect sound wrong.<br>
	For example, Do not just use (pos - lastpos) from the last frame's data for velocity, as this is not correct.  You need to time compensate it so it is given in units per <b>second</b>.<br>
	You could alter your pos - lastpos calculation to something like this. <br>
    <PRE>
	vel = (pos-lastpos) / time_taken_since_last_frame_in_seconds.
    </PRE>
    I.e. at 60fps the formula would look like this vel = (pos-lastpos) / 0.0166667.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::get3DListenerAttributes
    FMOD_INITFLAGS
    FMOD_VECTOR
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Set3DListenerAttributes(FMOD_EVENTSYSTEM *eventsystem, int listener, const FMOD_VECTOR *pos, const FMOD_VECTOR *vel, const FMOD_VECTOR *forward, const FMOD_VECTOR *up)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->set3DListenerAttributes(listener, pos, vel, forward, up);
}


/*
[API]
[
    [DESCRIPTION]
	This retrieves the position, velocity and orientation of the specified 3D sound listener.

    [PARAMETERS]
    'listener'  Listener ID in a multi-listener environment.  Specify 0 if there is only 1 listener.
	'pos'       Address of a variable that receives the position of the listener in world space, measured in distance units.    Optional.  Specify 0 to ignore. 
	'vel'       Address of a variable that receives the velocity of the listener measured in distance units <b>per second</b>.    Optional.  Specify 0 to ignore. 
	'forward'   Address of a variable that receives the forwards orientation of the listener.    Optional.  Specify 0 to ignore. 
	'up'        Address of a variable that receives the upwards orientation of the listener.    Optional.  Specify 0 to ignore. 

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::set3DListenerAttributes
    FMOD_VECTOR
]
*/
FMOD_RESULT F_API FMOD_EventSystem_Get3DListenerAttributes(FMOD_EVENTSYSTEM *eventsystem, int listener, FMOD_VECTOR *pos, FMOD_VECTOR *vel, FMOD_VECTOR *forward, FMOD_VECTOR *up)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->get3DListenerAttributes(listener, pos, vel, forward, up);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventSystem object will store internally.  Can be retrieved with EventSystem::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventSystem object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventSystem::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventSystem_SetUserData(FMOD_EVENTSYSTEM *eventsystem, void *userdata)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventSystem::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventSystem::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetUserData(FMOD_EVENTSYSTEM *eventsystem, void **userdata)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    For users that want to pre-load static sample FSB files into memory, this function can be used to stop FMOD from loading any FSB with the same filename from disk.

    [PARAMETERS]
    'filename'          File name that FMOD event system would use to load.  FMOD will compare this string against media path + fsb filename or just fsb filename by itself.
    'streaminstance'    If a bank is streaming, this is the instance number out of the total streams instances that might be possibly used for this bank (see 'Max Streams' in the wave banks settings).  For sample based banks just supply 0.  See remarks for more.
    'sound'             Pointer to a preloaded FSB file, with System::createSound.

    [RETURN_VALUE]

    [REMARKS]
    For data that has already been loaded into memory by the user, use FMOD_OPENMEMORY_POINT when creating a sound to stop it duplicating memory.<br>
    <br>
    If you use FMOD_OPENMEMORY_POINT, do not free the memory until you have called EventSystem::unloadFSB.<br>
    On Playstation 2, you cannot 'point' to VAG data in EE ram.  You will have to use FMOD_OPENMEMORY instead, then you can free the data from EE ram.<br>
    <br>
    <b>More on 'streaminstance'</b>.  If an event refers to a bank more than once, for example it has 'Max Playbacks' set to something higher than 1, say 4, then you will need to open the bank 4 times and call this function 4 times, each with a different instance number to stop FMOD from trying to load it from disk.<br>
    This number of instances will usually correspond to the number of streams specified in the wavebank screen under 'Max streams'.<br>
    Note though that the value set in designer might be too high.  It is worth being careful and counting what events use the bank at the same time otherwise you might be preloading too many streams that are not used, wasting memory.<br>
    As an example if you only called this function once, the first instance of the stream would be preloaded, but the other 3 would attempt to load from disk as if it was not preloaded.<br>
    streaminstance has no relevance to sample based banks, they are only ever opened once inside fmod, so 0 can be used here and only preload it once.<br>
    If you have 1 event with 1 sound that refers to the bank once, just supply 0.<br>
    

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::unloadFSB
    System::createSound
    System::createStream
    FMOD_MODE
]
*/
FMOD_RESULT F_API FMOD_EventSystem_PreloadFSB(FMOD_EVENTSYSTEM *eventsystem, const char *filename, int streaminstance, FMOD_SOUND *sound, FMOD_BOOL unloadprevious)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->preloadFSB(filename, streaminstance, (FMOD::Sound *)sound, unloadprevious ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    De-register a preloaded FSB from the event system.

    [PARAMETERS]
    'filename'          FSB filename to unregister.
    'streaminstance'    If a streaming fsb has been registered multiple times, this value represents which instance of the filename should be unloaded.

    [RETURN_VALUE]

    [REMARKS]
    Any references to this filename by the EventSystem internally will be loaded from disk as normal if this FSB is unregistered as a preloaded FSB.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::preloadFSB
]
*/
FMOD_RESULT F_API FMOD_EventSystem_UnloadFSB(FMOD_EVENTSYSTEM *eventsystem, const char *filename, int streaminstance)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->unloadFSB(filename, streaminstance);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventSystem_GetMemoryInfo(FMOD_EVENTSYSTEM *eventsystem, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventSystem *_eventsystem = (FMOD::EventSystem *)eventsystem;

    if (!_eventsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventsystem->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
	[DESCRIPTION]
    Release this event project and all the events/eventgroups that it contains.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Note: This function may block momentarily if there are asynchronous loads currently queued up due to FMOD_NONBLOCKING / FMOD_EVENT_NONBLOCKING use.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getProject
    EventSystem::getProjectByIndex
    EventSystem::unload
]
*/
FMOD_RESULT F_API FMOD_EventProject_Release(FMOD_EVENTPROJECT *eventproject)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->release();
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve information about this event project.

	[PARAMETERS]
    'index'     Address of a variable to receive the event project index.
    'name'      Address of a variable to receive the event project name.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getInfo
    Event::getInfo
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetInfo(FMOD_EVENTPROJECT *eventproject, FMOD_EVENT_PROJECTINFO *info)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getInfo(info);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves an event group object by name.

	[PARAMETERS]
    'name'          The name of an event group that belongs to this event project.
    'cacheevents'   If cacheevents is true then all event instances within this event group will be pre-allocated so that there are no memory allocs when getEvent is called.
    'group'         Address of a variable to receive the selected event group within this event project.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getGroupByIndex
    EventGroup::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetGroup(FMOD_EVENTPROJECT *eventproject, const char *name, FMOD_BOOL cacheevents, FMOD_EVENTGROUP **group)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getGroup(name, cacheevents ? true : false, (FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves an event group object by index.

	[PARAMETERS]
    'index'         The index of an event group within this event project.  Indices are 0 based.
    'cacheevents'   If cacheevents is true then all event instances within this event group will be pre-allocated so that there are no memory allocs when getEvent is called.
    'group'         Address of a variable to receive the selected event group within this event project.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getNumGroups
    EventProject::getGroup
    EventGroup::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetGroupByIndex(FMOD_EVENTPROJECT *eventproject, int index, FMOD_BOOL cacheevents, FMOD_EVENTGROUP **group)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getGroupByIndex(index, cacheevents ? true : false, (FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the number of event groups stored within this event project.

	[PARAMETERS]
    'numgroups'     Address of a variable to receive the number of groups within this event project.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetNumGroups(FMOD_EVENTPROJECT *eventproject, int *numgroups)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getNumGroups(numgroups);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event object by name.

	[PARAMETERS]
    'name'      The name of an event within this event project. Note: name must include full path including any event group names e.g. "group1/group2/myevent"
    'mode'      If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive the selected event within this event project.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with "<b>echo</b>" as the name parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    <br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an event handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>


    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getEventByProjectID
    EventGroup::getEventByIndex
    EventSystem::getGroup
    EventGroup::getGroup
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetEvent(FMOD_EVENTPROJECT *eventproject, const char *name, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getEvent(name, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event handle by a project unique id.

	[PARAMETERS]
    'projectid'     The project id of an event within this event project.  Unique ids can be found in the programmer report generated when the project is built, and the C header.
    'mode'          If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'         Address of a variable to receive the selected event within this event project.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with "<b>echo</b>" as the name parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    <br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an event handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getEvent
    EventProject::getNumEvents
    EventGroup::getEventByIndex
    EventSystem::getGroup
    EventGroup::getGroup
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetEventByProjectID(FMOD_EVENTPROJECT *eventproject, unsigned int projectid, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getEventByProjectID(projectid, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Returns the total number of events for this project only.

	[PARAMETERS]
    'numevents'     Address of a variable to receive the number of events in this project.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventProject::getEventByProjectID
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetNumEvents(FMOD_EVENTPROJECT *eventproject, int *numevents)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getNumEvents(numevents);
}


/*
[API]
[
    [DESCRIPTION]
    Load sample data for multiple events/eventgroups at once in an optimized way.

    [PARAMETERS]
    'eventid_array'             Address of an array of project IDs of events to load sample data for. Note: These are project IDs, not system IDs.
    'sizeof_eventid_array'      Number of project IDs in the eventid_array.
    'groupname_array'           Address of an array of eventgroup names to load sample data for. Note: eventgroup names must be specified using their full path.
    'sizeof_groupname_array'    Number of eventgroup names in the groupname_array.
    'eventmode'                 Use either FMOD_EVENT_DEFAULT for blocking behaviour or FMOD_EVENT_NONBLOCKING for non-blocking behaviour.

    [RETURN_VALUE]

    [REMARKS]
    This is the fastest way of loading a disparate assortment of events and eventgroups. It's faster than multiple calls to EventGroup::loadEventData
    because it globs together the information on what FSB subsounds are required and then performs one big FSB read to load them in all at the same time
    with minimal seeking.
    <p>
    Use this function when you want to load a pre-defined set of events and/or eventgroups in one big chunk e.g. at the start of a level. If you require more
    "random access" or "on-the-fly" loading of events/eventgroups then EventGroup::loadEventData may be a better fit.
    <p>
    Example :
    <p>

    <blockquote>
    <pre>
    const int SIZEOF_EVENTID_ARRAY = 4;
    int eventid_array[SIZEOF_EVENTID_ARRAY] = 
    {
    &nbsp;&nbsp;&nbsp;&nbsp;EVENT_EXAMPLES_FEATUREDEMONSTRATION_BASICS_SIMPLEEVENT,
    &nbsp;&nbsp;&nbsp;&nbsp;EVENT_EXAMPLES_FEATUREDEMONSTRATION_SEQUENCINGANDSTITCHING_PROGRAMMERSELECTED,
    &nbsp;&nbsp;&nbsp;&nbsp;EVENT_EXAMPLES_ADVANCEDTECHNIQUES_CAR,
    &nbsp;&nbsp;&nbsp;&nbsp;EVENT_EXAMPLES_ADVANCEDTECHNIQUES_LOOPBASEDMUSIC,
    };
    <p>
    const int SIZEOF_GROUPNAME_ARRAY = 2;
    char *groupname_array[SIZEOF_GROUPNAME_ARRAY] = 
    {
    &nbsp;&nbsp;&nbsp;&nbsp;"FeatureDemonstration/Randomization",
    &nbsp;&nbsp;&nbsp;&nbsp;"FeatureDemonstration/Effects",
    };
    <p>
    result = eventproject->loadSampleData(eventid_array, SIZEOF_EVENTID_ARRAY, groupname_array, SIZEOF_GROUPNAME_ARRAY, FMOD_DEFAULT);
    </pre>
    </blockquote>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventGroup::loadEventData
    EventGroup::freeEventData
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventProject_LoadSampleData(FMOD_EVENTPROJECT *eventproject, int *eventid_array, int sizeof_eventid_array, char **groupname_array, int sizeof_groupname_array, FMOD_EVENT_MODE eventmode)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->loadSampleData(eventid_array, sizeof_eventid_array, groupname_array, sizeof_groupname_array, eventmode);
}


/*
[API]
[
    [DESCRIPTION]
    Stop all events in this project.

    [PARAMETERS]
    'immediate'      A value to pass as the 'immediate' parameter to Event::stop

    [RETURN_VALUE]

    [REMARKS]
    This function simply iterates through all events in the project and calls Event::stop on them.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    Event::stop
]
*/
FMOD_RESULT F_API FMOD_EventProject_StopAllEvents(FMOD_EVENTPROJECT *eventproject, FMOD_BOOL immediate)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->stopAllEvents(immediate ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Cancels any queued up asynchronous loads caused by FMOD_EVENT_NONBLOCKING flag.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
    Note, if this function is called, the eventGroup that you are loading may only be half loaded.<br>
    The state of the eventgroup is set to FMOD_ERR_FILE_DISKEJECTED.  To clear this state and fully load the eventgroup, it may have to be unloaded with EventGroup::freeEventData and reloaded again with EventGroup::loadEventData.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventProject::stopAllEvents
    EventGroup::loadEventData
    EventGroup::freeEventData
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventProject_CancelAllLoads(FMOD_EVENTPROJECT *eventproject)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->cancelAllLoads();
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventProject object will store internally.  Can be retrieved with EventProject::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventProject object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventProject::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventProject::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventProject_SetUserData(FMOD_EVENTPROJECT *eventproject, void *userdata)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventProject::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventProject::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventProject::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetUserData(FMOD_EVENTPROJECT *eventproject, void **userdata)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventProject_GetMemoryInfo(FMOD_EVENTPROJECT *eventproject, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventProject *_eventproject = (FMOD::EventProject *)eventproject;

    if (!_eventproject)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventproject->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve information about this event group.

	[PARAMETERS]
    'index'     Address of a variable to receive the event group index.
    'name'      Address of a variable to receive the event group name.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventParameter::getInfo
    Event::getInfo
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetInfo(FMOD_EVENTGROUP *eventgroup, int *index, char **name)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getInfo(index, name);
}


/*
[API]
[
	[DESCRIPTION]
    Loads wave data and allocates event instances for all events within an event group.

	[PARAMETERS]
    'resource'  Type of wave data to load.  Either load samples, streams, or both.  See FMOD_EVENT_RESOURCE.
    'mode'      Use either FMOD_EVENT_DEFAULT for blocking behaviour or FMOD_EVENT_NONBLOCKING for non-blocking behaviour.

	[RETURN_VALUE]

	[REMARKS]
    Use EventGroup::freeEventData to unload wave data for this group.<br>
    Note that if another event in a different group is still using the wave data, it will not be freed until those events have had freeEventData called on them as well.  (On their parent group).<br>
    NOTE: Event instances will always be allocated by this function regardless of what parameters are passed in.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::freeEventData
    EventSystem::getGroup
    FMOD_EVENT_RESOURCE
    FMOD_EVENT_MODE
    EventProject::loadSampleData
]
*/
FMOD_RESULT F_API FMOD_EventGroup_LoadEventData(FMOD_EVENTGROUP *eventgroup, FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->loadEventData(resource, mode);
}


/*
[API]
[
	[DESCRIPTION]
    Free the wave data and event instances for an EventGroup and all subgroups under it or for just a single specified event.

	[PARAMETERS]
    'event'             Single event to free resources for. Specify 0 or NULL to ignore. Note: The specified event must exist in this EventGroup, not in a child of this EventGroup.
    'waituntilready'    If TRUE, this function will block until all pending asynchronous loads have completed before freeing the event data. If FALSE, this function will return FMOD_ERR_NOTREADY if any asynchronous loads are pending and it will NOT free any event data. Default = TRUE.
 
	[RETURN_VALUE]

	[REMARKS]
    If no event is specified then resources for all events in this EventGroup, and all EventGroups within this EventGroup, will be freed.<br>
    If an event is specified then all resources for all instances of that event only will be freed.<br>
    NOTE: This function does not completely remove events from memory, it simply frees any event instances and wave data allocated by them. To completely remove events from memory, use EventSystem::unload.<br>
    Use waituntilready = false in time-critical situations to avoid blocking the main thread. Note that if FMOD_ERR_NOTREADY is returned from this function then no event data was actually freed - you will need to call this function again until it succeeds.
    <p>
    Note: Do not call this function from an event callback!

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::loadEventData
    EventSystem::getGroup
    Event::release
]
*/
FMOD_RESULT F_API FMOD_EventGroup_FreeEventData(FMOD_EVENTGROUP *eventgroup, FMOD_EVENT *event, FMOD_BOOL waituntilready)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->freeEventData((FMOD::Event *)event, waituntilready ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves an event group's sub-group object by name.

	[PARAMETERS]
    'name'          The name of an event sub-group that belongs to this event group.
    'cacheevents'   If cacheevents is true then all event instances within this event group will be pre-allocated so that there are no memory allocs when getEvent is called.
    'group'         Address of a variable to receive the selected event sub-group within this event group.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event group?</u><br>
    An event group is a "folder" that stores events or sub-folders.  With these folders a hierarchical tree can be built to store events in a more logical manner.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event group from another <b>event group</b>, so if this event group object was "<b>examples</b>" we could then get the event group "<b>filters</b>" with "<b>filters</b>" as the name parameter.<br>
    In this example "<b>filters</b>" is the only sub-group below "<b>examples</b>" so no other sub-groups are available here.<br>
    <br>
    <br>
    If the programmer does not know which sub-groups are available or which sub-group index matches which sub-group name, the sound designer tool can output a programmer report that lists the group's sub-groups with the appropriate names and indices listed alongside them.<br>
    The only benefit of retrieving an object by index is that it is slightly faster to do so than to retrieve it by name.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetGroup(FMOD_EVENTGROUP *eventgroup, const char *name, FMOD_BOOL cacheevents, FMOD_EVENTGROUP **group)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getGroup(name, cacheevents ? true : false, (FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves an event group's sub-group object by index.

	[PARAMETERS]
    'index'         The index of an event sub-group within this event group.  Indices are 0 based.
    'cacheevents'   If cacheevents is true then all event instances within this event group will be pre-allocated so that there are no memory allocs when getEvent is called.
    'group'         Address of a variable to receive the selected event sub-group within this event group.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event group?</u><br>
    An event group is a "folder" that stores events or sub-folders.  With these folders a hierarchical tree can be built to store events in a more logical manner.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event group from another <b>event group</b>, so if this event group object was "<b>examples</b>" we could then get the event group "<b>filters</b>" with <b>0</b> as the index parameter.<br>
    In this example "<b>filters</b>" is the only sub-group below "<b>examples</b>" so no other sub-groups are available here.<br>
    <br>
    <br>
    If the programmer does not know which groups are available or which event group index matches which group name, the sound designer tool can output a programmer report that lists the group's sub-groups with the appropriate names and indices listed alongside them.<br>
    The only benefit of retrieving an object by index is that it is slightly faster to do so than to retrieve it by name.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getGroup
    EventGroup::getGroup
    EventGroup::getNumGroups
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetGroupByIndex(FMOD_EVENTGROUP *eventgroup, int index, FMOD_BOOL cacheevents, FMOD_EVENTGROUP **group)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getGroupByIndex(index, cacheevents ? true : false, (FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the eventgroup object to which this eventgroup belongs.

	[PARAMETERS]
    'group'     Address of a variable that receives a pointer to the eventgroup's parent eventgroup
 
	[RETURN_VALUE]

	[REMARKS]
    The top level eventgroup will return a parent of 0 or NULL, as it has no parent.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetParentGroup(FMOD_EVENTGROUP *eventgroup, FMOD_EVENTGROUP **group)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getParentGroup((FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the eventproject object to which this eventgroup belongs.

	[PARAMETERS]
    'group'     Address of a variable that receives a pointer to the eventgroup's parent eventproject
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getGroup
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetParentProject(FMOD_EVENTGROUP *eventgroup, FMOD_EVENTPROJECT **project)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getParentProject((FMOD::EventProject **)project);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the number of event groups stored within this event group.

	[PARAMETERS]
    'numgroups'     Adress of a variable to receive the number of groups within this event group.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getGroupByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetNumGroups(FMOD_EVENTGROUP *eventgroup, int *numgroups)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getNumGroups(numgroups);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve a an event object by name.

	[PARAMETERS]
    'name'      The name of an event within this event group.
    'mode'      If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'     Address of a variable to receive the selected event within this event group.
 
	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with "<b>echo</b>" as the name parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    <br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an invent handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>


    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getEventByIndex
    EventSystem::getGroup
    EventGroup::getGroup
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetEvent(FMOD_EVENTGROUP *eventgroup, const char *name, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getEvent(name, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event object by index for this group.

	[PARAMETERS]
    'index'      The index of an event within this event sub-group.  Indices are 0 based.
    'mode'       If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'      Address of a variable to receive the selected event within this event group.

	[RETURN_VALUE]

	[REMARKS]
    <u>What is an event?</u><br>
    An event is the leaf of the event group tree.  It is the actual sound to be played with complex behaviour designed by the sound designer.<br>
    <br>
    <img src="..\static\events.png"></img><br>
    In this case we are retrieving an event from an <b>event group</b>, so with the "<b>filters</b>" group we could get the echo event with <b>2</b> as the index parameter.<br>
    <br>
    <br>
    If the programmer does not know which events are available or which event index matches which event name, the sound designer tool can output a programmer report that lists the event group's events with the appropriate names and indices listed alongside them.<br>
    The only benefit of retrieving an object by index is that it is slightly faster to do so than to retrieve it by name.<br>
    <b>Note!</b><br>
    - An event is retrieved from a pool of events (created earlier if FMOD_EVENT_CACHEEVENTS flag was set in EventSystem::getGroup / EventGroup::getGroup).<br>
    - Data may not be loaded from the disk for this event, so this event may trigger disk access.  If you wish to pre-emp this use EventGroup::loadEventData first.
    - The pool of events has a size determined by the 'max playbacks' property in the FMOD Designer tool in the event's property sheet.<br>
    - The pointer to will be getting will be a pointer to one of these event instances.<br>
    - If you call this function more times than there are event instances, then an invent handle may be stolen, or may fail.  This behaviour also determined by the sound designer.  The behaviour may be to steal the oldest event in the pool, steal the quietest event in the pool, or simply fail this getEvent and return null as the event handle.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getEvent
    EventGroup::getNumEvents
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetEventByIndex(FMOD_EVENTGROUP *eventgroup, int index, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getEventByIndex(index, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the number of event events stored within this event group.

	[PARAMETERS]
    'numevents'     Adress of a variable to receive the number of events within this event group.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getEventByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetNumEvents(FMOD_EVENTGROUP *eventgroup, int *numevents)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getNumEvents(numevents);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event group property by name.

	[PARAMETERS]
    'propertyname'   Name of the property to retrieve. This is the name that was specified in FMOD Designer.
    'value'          Address of a variable to receive the event group property.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getPropertyByIndex
    EventGroup::getNumProperties
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetProperty(FMOD_EVENTGROUP *eventgroup, const char *propertyname, void *value)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getProperty(propertyname, value);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event group property by index.

	[PARAMETERS]
    'propertyindex'   Index of the property to retrieve.
    'value'           Address of a variable to receive the event group property.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getProperty
    EventGroup::getNumProperties
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetPropertyByIndex(FMOD_EVENTGROUP *eventgroup, int propertyindex, void *value)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getPropertyByIndex(propertyindex, value);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of properties for an event group.

	[PARAMETERS]
    'numproperties'        Address of a variable to receive the number of properties for this event group.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getPropertyByIndex
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetNumProperties(FMOD_EVENTGROUP *eventgroup, int *numproperties)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getNumProperties(numproperties);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the current state of an event group.

	[PARAMETERS]
    'state'     Address of a variable that receives the event group's current state.

	[RETURN_VALUE]

	[REMARKS]
    When FMOD_EVENT_STATE_PLAYING is set, at least one event in the group is playing.<br>
    When FMOD_EVENT_STATE_LOADING is set, at least one event in this eventgroup is loading, else no events in this eventgroup are loading.<br>
    FMOD_EVENT_STATE_LOADING, FMOD_EVENT_STATE_ERROR or FMOD_EVENT_STATE_READY will be the state after using EventGroup::loadEventData.<br>
    <br>
    Note: The absence of FMOD_EVENT_STATE_LOADING does not imply that <b>all</b> event data is loaded, just that nothing is in the process of loading at this point in time.<br

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENT_STATE
    EventGroup::loadEventData
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetState(FMOD_EVENTGROUP *eventgroup, FMOD_EVENT_STATE *state)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getState(state);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventGroup object will store internally.  Can be retrieved with EventGroup::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventGroup object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventGroup::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventGroup::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventGroup_SetUserData(FMOD_EVENTGROUP *eventgroup, void *userdata)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventGroup::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventGroup::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventGroup::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetUserData(FMOD_EVENTGROUP *eventgroup, void **userdata)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventGroup_GetMemoryInfo(FMOD_EVENTGROUP *eventgroup, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventGroup *_eventgroup = (FMOD::EventGroup *)eventgroup;

    if (!_eventgroup)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventgroup->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve information about this event category.

	[PARAMETERS]
    'index'      Address of a variable to receive the event category's index.
    'name'       Address of a variable to receive the event category's name.
 
	[RETURN_VALUE]

	[REMARKS]
    Mainly used for display purposes, this function returns a pointer to memory containing the event category's name.  Do not modify or try to free this memory.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategory
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetInfo(FMOD_EVENTCATEGORY *eventcategory, int *index, char **name)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getInfo(index, name);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event category object by name.

	[PARAMETERS]
    'name'           The name of an event category that belongs to this event category.
    'category'       Address of a variable to receive the selected event category within this event category.
 
	[RETURN_VALUE]

	[REMARKS]
    Sub-categories can be retrieved by specifying their full path relative to this category e.g. "cars/racers".

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getCategoryByIndex
    EventSystem::getCategory
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetCategory(FMOD_EVENTCATEGORY *eventcategory, const char *name, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getCategory(name, (FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event category object by index.

	[PARAMETERS]
    'index'        The index of an event category within this event category.  Indices are 0 based.
    'category'     Address of a variable to receive the event category object.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getCategory
    EventSystem::getCategory
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetCategoryByIndex(FMOD_EVENTCATEGORY *eventcategory, int index, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getCategoryByIndex(index, (FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of sub-categories below this event category.

	[PARAMETERS]
    'numcategories'        Address of a variable to receive the number of categories in this category.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getCategory
    EventSystem::getCategory
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetNumCategories(FMOD_EVENTCATEGORY *eventcategory, int *numcategories)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getNumCategories(numcategories);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event object by index.

	[PARAMETERS]
    'index'        The index of an event within this event category.  Indices are 0 based.
    'mode'         If not already loaded with EventGroup::loadEventData, this FMOD_EVENT_MODE flag will determine if data should be loaded from disk synchronously or asynchronously.  It also allows an 'info only' event retreival (events that cant be played) and can be used to produce an error on disk access.
    'event'        Address of a variable to receive the event object.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategory
    EventCategory::getNumEvents
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetEventByIndex(FMOD_EVENTCATEGORY *eventcategory, int index, FMOD_EVENT_MODE mode, FMOD_EVENT **event)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getEventByIndex(index, mode, (FMOD::Event **)event);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of events within this event category.

	[PARAMETERS]
    'numcategories'        Address of a variable to receive the number of events in this cateogry
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getCategory
    EventCategory::getEventByIndex
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetNumEvents(FMOD_EVENTCATEGORY *eventcategory, int *numevents)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getNumEvents(numevents);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the eventcategory object to which this eventcategory belongs.

	[PARAMETERS]
    'category'     Address of a variable that receives a pointer to the eventcategory's parent eventcategory
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getCategory
    EventSystem::getCategory
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetParentCategory(FMOD_EVENTCATEGORY *eventcategory, FMOD_EVENTCATEGORY **category)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getParentCategory((FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Stops all events in this category and subcategories.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventCategory_StopAllEvents(FMOD_EVENTCATEGORY *eventcategory)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->stopAllEvents();
}


/*
[API]
[
	[DESCRIPTION]
    Sets the overall volume of an event category.

	[PARAMETERS]
    'volume'        Volume level of the event category.  0.0 = silent, 1.0 = full volume (default).
 
	[RETURN_VALUE]

	[REMARKS]
    An event category can have several events playing under it at once so this function scales all relevant event volumes for this event category.<br>
    This function is not to be used unless needed for runtime reasons, as the sound designer will have set the appropriate event category volume level in the FMOD Designer tool.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getVolume
]
*/
FMOD_RESULT F_API FMOD_EventCategory_SetVolume(FMOD_EVENTCATEGORY *eventcategory, float volume)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->setVolume(volume);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the overall volume of an event category.

	[PARAMETERS]
    'volume'        Address of a variable to receive the current volume level of the event category.  0.0 = silent, 1.0 = full volume (default).
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::setVolume
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetVolume(FMOD_EVENTCATEGORY *eventcategory, float *volume)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getVolume(volume);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the overall pitch of an event category.

	[PARAMETERS]
    'pitch'         Pitch level of the event category.  0.0 = normal pitch (default).
    'units'         The units in which the new pitch level is specified.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getPitch
    FMOD_EVENT_PITCHUNITS
]
*/
FMOD_RESULT F_API FMOD_EventCategory_SetPitch(FMOD_EVENTCATEGORY *eventcategory, float pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->setPitch(pitch, units);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the overall pitch of an event category.

	[PARAMETERS]
    'pitch'         Address of a variable to receive the current pitch level of the event category.  0.0 = normal pitch (default).
    'units'         The desired units for the retrieved pitch value.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::setPitch
    FMOD_EVENT_PITCHUNITS
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetPitch(FMOD_EVENTCATEGORY *eventcategory, float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getPitch(pitch, units);
}


/*
[API]
[
	[DESCRIPTION]
    Pauses or unpauses an event category for runtime reasons.

	[PARAMETERS]
    'paused'        Paused state of the event category.  true = paused, false = unpaused.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getPaused
]
*/
FMOD_RESULT F_API FMOD_EventCategory_SetPaused(FMOD_EVENTCATEGORY *eventcategory, FMOD_BOOL paused)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->setPaused(paused ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the paused state of an event category.

	[PARAMETERS]
    'paused'        Address of a variable to receive the paused state of the event category.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::setPaused
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetPaused(FMOD_EVENTCATEGORY *eventcategory, FMOD_BOOL *paused)
{
    FMOD_RESULT result;
    bool paused2;
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _eventcategory->getPaused(&paused2);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = paused2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
	[DESCRIPTION]
    Pauses or unpauses an event category for runtime reasons.

	[PARAMETERS]
    'mute'        Mute the event category.  true = muted, false = unmuted.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::getMute
]
*/
FMOD_RESULT F_API FMOD_EventCategory_SetMute(FMOD_EVENTCATEGORY *eventcategory, FMOD_BOOL mute)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->setMute(mute ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the mute state of an event category.

	[PARAMETERS]
    'mute'        Address of a variable to receive the mute state of the event category.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventCategory::setMute
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetMute(FMOD_EVENTCATEGORY *eventcategory, FMOD_BOOL *mute)
{
    FMOD_RESULT result;
    bool mute2;
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _eventcategory->getMute(&mute2);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = mute2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves a pointer to a lower level ChannelGroup class, mainly so that the programmer can add a custom DSP effect with ChannelGroup::addDSP.

	[PARAMETERS]
    'channelgroup'  Address of a variable to receive a pointer to a low level ChannelGroup class.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetChannelGroup(FMOD_EVENTCATEGORY *eventcategory, FMOD_CHANNELGROUP **channelgroup)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getChannelGroup((FMOD::ChannelGroup **)channelgroup);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventCategory object will store internally.  Can be retrieved with EventCategory::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventCategory object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventCategory::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventCategory::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventCategory_SetUserData(FMOD_EVENTCATEGORY *eventcategory, void *userdata)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventCategory::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventCategory::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventCategory::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetUserData(FMOD_EVENTCATEGORY *eventcategory, void **userdata)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventCategory_GetMemoryInfo(FMOD_EVENTCATEGORY *eventcategory, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventCategory *_eventcategory = (FMOD::EventCategory *)eventcategory;

    if (!_eventcategory)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventcategory->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
    [DESCRIPTION]
    Release this event instance back to the event system so it can be reused.

    [PARAMETERS]
    'freeeventdata'     Set this to true to free event data for this event instance.
    'waituntilready'    If TRUE, this function will block until all pending asynchronous loads have completed before freeing the event data. If FALSE, this function will return FMOD_ERR_NOTREADY if any asynchronous loads are pending and it will NOT free any event data. Default = TRUE.

    [RETURN_VALUE]

    [REMARKS]
    Note: This function is currently only for when you've specified >0 value for FMOD_EVENT_LOADINFO.sizeof_instancepool_simple.
    <p>
    When using an event instance pool (by specifying a >0 value in FMOD_EVENT_LOADINFO.sizeof_instancepool_simple) this function becomes very important.
    Use this function to release event instances back to the instance pool so they can be reused. If you don't release event instances back to the instance pool
    it may be possible for events with high "Steal priority" to hog the instance pool, not allowing events with low "Steal priority" to be acquired.
    <p>
    When using an event instance pool for events with different "Steal priorities", always release event instances when you're finished with them!<br>
    <br>
    Use waituntilready = false in time-critical situations to avoid blocking the main thread. Note that if FMOD_ERR_NOTREADY is returned from this function then no event data was actually freed - you will need to call this function again until it succeeds.
    <p>
    Note: Do not call this function from an event callback!

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventGroup::getEvent
    EventGroup::getEventByIndex
    EventGroup::freeEventData
]
*/
FMOD_RESULT F_API FMOD_Event_Release(FMOD_EVENT *event, FMOD_BOOL freeeventdata, FMOD_BOOL waituntilready)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->release(freeeventdata ? true : false, waituntilready ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Start this event playing.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Call Event::stop to halt playback of an event.<br>
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::stop
    EventGroup::getEvent
    EventGroup::getEventByIndex
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_Event_Start(FMOD_EVENT *event)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->start();
}


/*
[API]
[
	[DESCRIPTION]
    Stop this event playing.

	[PARAMETERS]
    'immediate'      Set this to true to force the event to stop immediately, ignoring the "Fadeout time" property
 
	[RETURN_VALUE]

	[REMARKS]
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::start
    EventGroup::getEvent
    EventGroup::getEventByIndex
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_Event_Stop(FMOD_EVENT *event, FMOD_BOOL immediate)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->stop(immediate ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves information about the event.

	[PARAMETERS]
    'index'      Address of a variable to receive the event group's index. Specify 0 or NULL to ignore.
    'name'       Address of a variable to receive the event name. Specify 0 or NULL to ignore.
    'info'       Address of an FMOD_EVENT_INFO structure to receive extended event information. Specify 0 or NULL to ignore.
 
	[RETURN_VALUE]

	[REMARKS]
    The FMOD_EVENT_INFO structure has members that need to be initialized before Event::getInfo is called. Always initialize the FMOD_EVENT_INFO structure before calling Event::getInfo!

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getEvent
    EventGroup::getEventByIndex
    EventParameter::getInfo
    FMOD_EVENT_INFO
]
*/
FMOD_RESULT F_API FMOD_Event_GetInfo(FMOD_EVENT *event, int *index, char **name, FMOD_EVENT_INFO *info)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getInfo(index, name, info);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the current state of an event.

	[PARAMETERS]
    'state'     Address of a variable that receives the event's current state.

	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::loadEventData
    EventGroup::getEvent
    FMOD_EVENT_STATE
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_Event_GetState(FMOD_EVENT *event, FMOD_EVENT_STATE *state)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getState(state);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the eventgroup object to which this event belongs.

	[PARAMETERS]
     'group'     Address of a variable that receives a pointer to the event's parent eventgroup

	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventGroup::getEvent
    EventGroup::getEventByIndex
]
*/
FMOD_RESULT F_API FMOD_Event_GetParentGroup(FMOD_EVENT *event, FMOD_EVENTGROUP **group)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getParentGroup((FMOD::EventGroup **)group);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves a pointer to a lower level ChannelGroup class, mainly so that the programmer can add a custom DSP effect with ChannelGroup::addDSP.

	[PARAMETERS]
    'channelgroup'  Address of a variable to receive a pointer to a low level ChannelGroup class.
 
	[RETURN_VALUE]

	[REMARKS]
    If you get FMOD_ERR_DSP_NOTFOUND when using the retrieved channelgroup, then
    the event system has optimized the channelgroup's DSP unit away to save memory.
    You can force the channelgroup to contain a DSP unit with the FMOD_EVENT_USERDSP flag.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_RESULT
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_Event_GetChannelGroup(FMOD_EVENT *event, FMOD_CHANNELGROUP **channelgroup)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getChannelGroup((FMOD::ChannelGroup **)channelgroup);
}


/*
[API]
[
	[DESCRIPTION]
    Sets a callback so that when certain event behaviours happen, they can be caught by the user.

	[PARAMETERS]
    'callback'      Pointer to a callback to be called by FMOD.
    'userdata'      Userdata pointer to be passed to callback.
 
	[RETURN_VALUE]

	[REMARKS]
    wav sync points are supported.<br>
    These can be created by placing 'markers' in the original source wavs using a tool such as Sound Forge or Cooledit.<br>
    FMOD_EVENT_CALLBACKTYPE_SYNCPOINT callbacks will be automatically generated when these markers are encountered.
    <p>
    NOTE: If you call this function on an FMOD_EVENT_INFOONLY event, the callback will be set for ALL instances of the event.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_EVENT_CALLBACK
    FMOD_EVENT_CALLBACKTYPE
]
*/
FMOD_RESULT F_API FMOD_Event_SetCallback(FMOD_EVENT *event, FMOD_EVENT_CALLBACK callback, void *userdata)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setCallback(callback, userdata);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event parameter object by name.

	[PARAMETERS]
    'name'           The name of an event parameter that belongs to this event.
    'parameter'      Address of a variable to receive the selected event parameter within this event.
 
	[RETURN_VALUE]

	[REMARKS]
    Each event will have a list of parameters to control the playback behaviour of the event.  For example, if a sound designer made a car engine event, one of the parameters might be 'RPM'.<br>
    If the programmer does not know which parameters are available, the sound designer tool can output a programmer report that lists the event's parameters with the appropriate names and indices listed alongside them.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getParameterByIndex
    EventGroup::getEvent
    EventGroup::getEventByIndex
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_Event_GetParameter(FMOD_EVENT *event, const char *name, FMOD_EVENTPARAMETER **parameter)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getParameter(name, (FMOD::EventParameter **)parameter);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event parameter by index.

	[PARAMETERS]
    'index'        The index of an event parameter within this event.  Indices are 0 based.  Pass -1 to retrieve this event's primary parameter.
    'parameter'    Address of a variable to receive the event parameter object.
 
	[RETURN_VALUE]

	[REMARKS]
    Each event will have a list of parameters to control the playback behaviour of the event.  For example, if a sound designer made a car engine event, one of the parameters might be 'RPM'.<br>
    If the programmer does not know which parameters are available or which index matches which parameter, the sound designer tool can output a programmer report that lists the event's parameters with the appropriate names and indices listed alongside them.<br>
    The only benefit of retrieving a parameter by index is that it is slightly faster to do so than to retrieve it by name.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getParameter
    Event::getNumParameters
    EventGroup::getEvent
    EventGroup::getEventByIndex
]
*/
FMOD_RESULT F_API FMOD_Event_GetParameterByIndex(FMOD_EVENT *event, int index, FMOD_EVENTPARAMETER **parameter)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getParameterByIndex(index, (FMOD::EventParameter **)parameter);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of parameters for an event.

	[PARAMETERS]
    'numparameters'        Address of a variable to receive the number of parameters for this event.
 
	[RETURN_VALUE]

	[REMARKS]
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getParameterByIndex
]
*/
FMOD_RESULT F_API FMOD_Event_GetNumParameters(FMOD_EVENT *event, int *numparameters)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getNumParameters(numparameters);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event user property by name.

	[PARAMETERS]
    'propertyname'   Name of the user property to retrieve. This is the name that was specified in FMOD Designer.
    'value'          Address of a variable to receive the event user property.
    'this_instance'  If TRUE then retrieve the per-instance user property value, if FALSE then retrieve the parent (FMOD_EVENT_INFOONLY) event's user property value.
 
	[RETURN_VALUE]

	[REMARKS]
    A parent, or FMOD_EVENT_INFOONLY, event is the prototype that all its event instances are based on. An event instance obtained by using any of the getEventXXX functions
    will be initialized with the current property values of its parent event. After an event instance is obtained, its property values may be modified using Event::setProperty and
    Event::setPropertyByIndex so that they differ from their parent event's properties. Use the 'this_instance' parameter to specify whether to retrieve the property value of the 
    parent event or the specific event instance.
    <p>
    Note: This function is used to access user properties only. To access built-in event properties use Event::getPropertyByIndex.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getPropertyByIndex
    Event::setProperty
    Event::setPropertyByIndex
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_Event_GetProperty(FMOD_EVENT *event, const char *propertyname, void *value, FMOD_BOOL this_instance)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getProperty(propertyname, value, this_instance ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event property by index.

	[PARAMETERS]
    'propertyindex'   Index of the property to retrieve. See FMOD_EVENT_PROPERTY for details.
    'value'           Address of a variable to receive the event property.
    'this_instance'   If TRUE then retrieve the per-instance property value, if FALSE then retrieve the parent (FMOD_EVENT_INFOONLY) event's property value.

	[RETURN_VALUE]

	[REMARKS]
    A parent, or FMOD_EVENT_INFOONLY, event is the prototype that all its event instances are based on. An event instance obtained by using any of the getEventXXX functions
    will be initialized with the current property values of its parent event. After an event instance is obtained, its property values may be modified using Event::setProperty and
    Event::setPropertyByIndex so that they differ from their parent event's properties. Use the 'this_instance' parameter to specify whether to retrieve the property value of the 
    parent event or the specific event instance.
    <p>
    To access user properties by index, add FMOD_EVENTPROPERTY_USER_BASE to propertyindex e.g. to retrieve user property 2, set propertyindex to FMOD_EVENTPROPERTY_USER_BASE + 2.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getProperty
    Event::getNumProperties
    Event::setProperty
    Event::setPropertyByIndex
    EventGroup::getEvent
    FMOD_EVENT_PROPERTY
]
*/
FMOD_RESULT F_API FMOD_Event_GetPropertyByIndex(FMOD_EVENT *event, int propertyindex, void *value, FMOD_BOOL this_instance)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getPropertyByIndex(propertyindex, value, this_instance ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Set an event user property by name.

	[PARAMETERS]
    'propertyname'   Name of the user property to set. This is the name that was specified in FMOD Designer.
    'value'          Pointer to the new value for this event user property.
    'this_instance'  If TRUE then set the per-instance user property value, if FALSE then set the user property value of all event instances and also the parent (FMOD_EVENT_INFOONLY) event.

	[RETURN_VALUE]

	[REMARKS]
    A parent, or FMOD_EVENT_INFOONLY, event is the prototype that all its event instances are based on. An event instance obtained by using any of the getEventXXX functions
    will be initialized with the current property values of its parent event. After an event instance is obtained, its property values may be modified using Event::setProperty and
    Event::setPropertyByIndex so that they differ from their parent event's properties. Use the 'this_instance' parameter to specify whether to set the property value of all event instances 
    and also the parent event or just the specific event instance.
    <p>
    Note: This function is used to access user properties only. To access built-in event properties use Event::setPropertyByIndex.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getProperty
    Event::setPropertyByIndex
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_Event_SetProperty(FMOD_EVENT *event, const char *propertyname, void *value, FMOD_BOOL this_instance)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setProperty(propertyname, value, this_instance ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Set an event property by index.

	[PARAMETERS]
    'propertyindex'   Index of the property to set. See FMOD_EVENT_PROPERTY for details.
    'value'           Pointer to the new value for this event property.
    'this_instance'  If TRUE then set the per-instance property value, if FALSE then set the property value of all event instances and also the parent (FMOD_EVENT_INFOONLY) event.

	[RETURN_VALUE]

	[REMARKS]
    A parent, or FMOD_EVENT_INFOONLY, event is the prototype that all its event instances are based on. An event instance obtained by using any of the getEventXXX functions
    will be initialized with the current property values of its parent event. After an event instance is obtained, its property values may be modified using Event::setProperty and
    Event::setPropertyByIndex so that they differ from their parent event's properties. Use the 'this_instance' parameter to specify whether to set the property value of all event instances 
    and also the parent event or just the specific event instance.
    <p>
    To access user properties by index, add FMOD_EVENTPROPERTY_USER_BASE to propertyindex e.g. to set user property 2, set propertyindex to FMOD_EVENTPROPERTY_USER_BASE + 2.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getProperty
    Event::setProperty
    EventGroup::getEvent
    FMOD_EVENT_PROPERTY
]
*/
FMOD_RESULT F_API FMOD_Event_SetPropertyByIndex(FMOD_EVENT *event, int propertyindex, void *value, FMOD_BOOL this_instance)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setPropertyByIndex(propertyindex, value, this_instance ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the number of properties for an event.

	[PARAMETERS]
    'numproperties'        Address of a variable to receive the number of properties for this event.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getPropertyByIndex
]
*/
FMOD_RESULT F_API FMOD_Event_GetNumProperties(FMOD_EVENT *event, int *numproperties)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getNumProperties(numproperties);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve name or index information about a user property.

    [PARAMETERS]
    'propertyindex'     Pointer to a user property index. See remarks for details.
    'propertyname'      Pointer to a user property name. See remarks for details.

    [RETURN_VALUE]

    [REMARKS]
    Use this function to retrieve a user property's name from its index or, conversely, its index from its name:
    <p>
    If "*propertyname" is non-NULL on entry then this function will set "*propertyindex" to the index of the user property called "*propertyname".<br>
    If "*propertyname" is NULL on entry then this function will set "*propertyname" to the name of the user property with index "*propertyindex".<br>
    <p>
    If the specified user property is not found then FMOD_ERR_INVALID_PARAM will be returned.
    <p>
    <b>Note!</b> This function works on user properties only. When specifying "propertyindex" on entry, remember that user property indices begin at FMOD_EVENTPROPERTY_USER_BASE.<br>
    <b>Note!</b> Do not free the "*propertyname" pointer obtained from this function! FMOD owns it.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_Event_GetPropertyInfo(FMOD_EVENT *event, int *propertyindex, char **propertyname, FMOD_EVENTPROPERTY_TYPE *type)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getPropertyInfo(propertyindex, propertyname, type);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve an event category that this event belongs to.

	[PARAMETERS]
    'category'        Address of a variable to receive the event category.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getInfo
    EventGroup::getEvent
]
*/
FMOD_RESULT F_API FMOD_Event_GetCategory(FMOD_EVENT *event, FMOD_EVENTCATEGORY **category)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getCategory((FMOD::EventCategory **)category);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the overall volume of an event.

	[PARAMETERS]
    'volume'        Volume level of the event.  0.0 = silent, 1.0 = full volume (default).
 
	[RETURN_VALUE]

	[REMARKS]
    An event can have several hardware/software voices playing under it at once so this function scales all relevant voice volumes for this event.<br>
    This function is not to be used unless needed for runtime reasons, as the sound designer will have set the appropriate event volume level in the FMOD Designer tool.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getVolume
]
*/
FMOD_RESULT F_API FMOD_Event_SetVolume(FMOD_EVENT *event, float volume)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setVolume(volume);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the overall volume of an event.

	[PARAMETERS]
    'volume'        Address of a variable to receive the current volume level of the event.  0.0 = silent, 1.0 = full volume (default).
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::setVolume
]
*/
FMOD_RESULT F_API FMOD_Event_GetVolume(FMOD_EVENT *event, float *volume)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getVolume(volume);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the overall pitch of an event.

	[PARAMETERS]
    'pitch'        Pitch level of the event.  0.0 = normal pitch (default).
    'units'        The units in which the new pitch level is specified.
 
	[RETURN_VALUE]

	[REMARKS]
    An event can have several hardware/software voices playing under it at once so this function scales all relevant voice pitches for this event.<br>
    This function is not to be used unless needed for runtime reasons, as the sound designer will have set the appropriate event pitch level in the FMOD Designer tool.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getPitch
    FMOD_EVENT_PITCHUNITS
]
*/
FMOD_RESULT F_API FMOD_Event_SetPitch(FMOD_EVENT *event, float pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setPitch(pitch, units);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the overall pitch of an event.

	[PARAMETERS]
    'pitch'        Address of a variable to receive the current pitch level of the event.  0.0 = normal pitch (default).
    'units'        The desired units for the retrieved pitch value.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::setPitch
    FMOD_EVENT_PITCHUNITS
]
*/
FMOD_RESULT F_API FMOD_Event_GetPitch(FMOD_EVENT *event, float *pitch, FMOD_EVENT_PITCHUNITS units)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getPitch(pitch, units);
}


/*
[API]
[
	[DESCRIPTION]
    Pauses or unpauses an event.

	[PARAMETERS]
    'paused'        Paused state of the event.  true = paused, false = unpaused.
 
	[RETURN_VALUE]

	[REMARKS]
    An event can have several hardware/software voices playing under it at once so this function pauses all relevant voices for this event.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getPaused
]
*/
FMOD_RESULT F_API FMOD_Event_SetPaused(FMOD_EVENT *event, FMOD_BOOL paused)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setPaused(paused ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the paused state of an event.

	[PARAMETERS]
    'paused'        Address of a variable to receive the paused state of the event.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::setPaused
]
*/
FMOD_RESULT F_API FMOD_Event_GetPaused(FMOD_EVENT *event, FMOD_BOOL *paused)
{
    FMOD_RESULT result;
    bool paused2;
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _event->getPaused(&paused2);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = paused2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
	[DESCRIPTION]
    Mutes or unmutes an event.

	[PARAMETERS]
    'mute'        Mute state of the event.  true = muted, false = unmuted.
 
	[RETURN_VALUE]

	[REMARKS]
    An event can have several hardware/software voices playing under it at once so this function mutes all relevant voices for this event.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::getMute
]
*/
FMOD_RESULT F_API FMOD_Event_SetMute(FMOD_EVENT *event, FMOD_BOOL mute)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setMute(mute ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the muted state of an event.

	[PARAMETERS]
    'mute'        Address of a variable to receive the muted state of the event.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::setMute
]
*/
FMOD_RESULT F_API FMOD_Event_GetMute(FMOD_EVENT *event, FMOD_BOOL *mute)
{
    FMOD_RESULT result;
    bool mute2;
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _event->getMute(&mute2);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = mute2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
	[DESCRIPTION]
    Sets the 3d position and velocity of an event.

	[PARAMETERS]
    'position'      Position in 3D space of the event.  Specifying 0 / null will ignore this parameter.
    'velocity'      Velocity in 'distance units per second' in 3D space of the event.  See remarks.   Specifying 0 / null will ignore this parameter.
    'orientation'   Orientation of the event sound cone.  Only used if the event has a cone specified to determine cone detection, otherwise just specify 0 / null.  Specifying 0 / null will ignore this parameter.
 
	[RETURN_VALUE]

	[REMARKS]
	A 'distance unit' is specified in the FMOD Designer tool and are the distance units used by the game (i.e. feet, meters, inches, centimeters etc).  
    An event has to be 3D to have its 3d position and velocity set.<br />
	<br />
	Before getting an event with 'just fail if quietest' max playbacks
	behaviour, this function should be called on an EVENT_INFOONLY event to
	allow the event system to estimate volume. The various getEvent* functions
	copy the 3D attributes from the EVENT_INFOONLY event to the event that is
	returned, so it is not necessary to set the 3D attributes again after
	getting a real event.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::get3DAttributes
]
*/
FMOD_RESULT F_API FMOD_Event_Set3DAttributes(FMOD_EVENT *event, const FMOD_VECTOR *position, const FMOD_VECTOR *velocity, const FMOD_VECTOR *orientation)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->set3DAttributes(position, velocity, orientation);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the position and velocity of an event.

	[PARAMETERS]
    'position'      Address of a variable that receives the position in 3D space of the event.  Optional.  Specify 0 to ignore. 
    'velocity'      Address of a variable that receives the velocity in 'distance units per second' in 3D space of the event.  See remarks.  Optional.  Specify 0 to ignore. 
    'orientation'   Address of a variable that receives the orientation of the event.  Optional.  Specify 0 to ignore.  Only used for events with sound cones specified.
 
	[RETURN_VALUE]

	[REMARKS]
	A 'distance unit' is specified in the FMOD Designer tool and are the distance units used by the game (i.e. feet, meters, inches, centimeters etc).  
    An event has to be 3D to have its 3d position and velocity set.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::set3DAttributes
]
*/
FMOD_RESULT F_API FMOD_Event_Get3DAttributes(FMOD_EVENT *event, FMOD_VECTOR *position, FMOD_VECTOR *velocity, FMOD_VECTOR *orientation)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->get3DAttributes(position, velocity, orientation);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the EAX or software based occlusion factors for an event.
    This function can be called to produce the same audible effects as the FMOD geometry engine, just without the built in polygon processing.

	[PARAMETERS]
    'directocclusion'   Occlusion factor for a voice for the direct path. 0.0 = not occluded. 1.0 = fully occluded. Default = 0.0. 
    'reverbocclusion'   Occlusion factor for a voice for the reverb mix. 0.0 = not occluded. 1.0 = fully occluded. Default = 0.0. 
 
	[RETURN_VALUE]

	[REMARKS]
    This function does not go through and overwrite the channel occlusion factors, it calls ChannelGroup::set3DOcclusion.
    This means that final occlusion values will be affected by both Event occlusion and geometry (if any).<br><br>
    With EAX based sound cards, or I3DL2 based hardware accelerated voices, this will attenuate the sound and frequencies.
    With non EAX or I3DL2 harward accelerated voices, then the volume is attenuated by the directOcclusion factor.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::get3DOcclusion
    Event::setReverbProperties
    ChannelGroup::set3DOcclusion
]
*/
FMOD_RESULT F_API FMOD_Event_Set3DOcclusion(FMOD_EVENT *event, float directocclusion, float reverbocclusion)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->set3DOcclusion(directocclusion, reverbocclusion);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the the EAX or software based occlusion factors for an event.

	[PARAMETERS]
    'directocclusion'   Address of a variable that receives the occlusion factor for a voice for the direct path. 0.0 = not occluded. 1.0 = fully occluded. Default = 0.0. Optional. Specify 0 or NULL to ignore. 
    'reverbocclusion'   Address of a variable that receives the occlusion factor for a voice for the reverb mix. 0.0 = not occluded. 1.0 = fully occluded. Default = 0.0. Optional. Specify 0 or NULL to ignore. 
 
	[RETURN_VALUE]

	[REMARKS]
    With EAX based sound cards, or I3DL2 based hardware accelerated voices, this will attenuate the sound and frequencies.
    With non EAX or I3DL2 harward accelerated voices, then the volume is attenuated by the directOcclusion factor. 

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    Event::set3DOcclusion
]
*/
FMOD_RESULT F_API FMOD_Event_Get3DOcclusion(FMOD_EVENT *event, float *directocclusion, float *reverbocclusion)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->get3DOcclusion(directocclusion, reverbocclusion);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the event specific reverb properties, including things like wet/dry mix (Room/Direct), and things like obstruction and occlusion properties.

	[PARAMETERS]
    'prop'  Pointer to a FMOD_REVERB_CHANNELPROPERTIES structure definition.
 
	[RETURN_VALUE]

	[REMARKS]
    This will scale with the value set by the designer in the event properties.<br>
    <br>
    On PlayStation2, the 'Room' parameter is the only parameter supported. The hardware only allows 'on' or 'off', so the reverb will be off when 'Room' is -10000 and on for every other value.<br>
    <br>
    NOTE: This function overrides values set with Event::set3DOcclusion. If you need Event::set3DOcclusion functionality then factor it into your FMOD_REVERB_CHANNELPROPERTIES values.

    [PLATFORMS]
    Win32, Win64, Xbox360, PlayStation 2, PlayStation 3

	[SEE_ALSO]
    Event::getReverbProperties
    System::setReverbProperties
    FMOD_REVERB_CHANNELPROPERTIES
    Event::set3DOcclusion
]
*/
FMOD_RESULT F_API FMOD_Event_SetReverbProperties(FMOD_EVENT *event, const FMOD_REVERB_CHANNELPROPERTIES *props)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setReverbProperties(props);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the current reverb properties for this event.

	[PARAMETERS]
    'prop'      Address of a variable to receive the FSOUND_REVERB_CHANNELPROPERTIES information.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Xbox360, PlayStation 2, PlayStation 3

	[SEE_ALSO]
    Event::setReverbProperties
    FMOD_REVERB_CHANNELPROPERTIES
]
*/
FMOD_RESULT F_API FMOD_Event_GetReverbProperties(FMOD_EVENT *event, FMOD_REVERB_CHANNELPROPERTIES *props)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getReverbProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the Event object will store internally.  Can be retrieved with Event::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the Event object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using Event::getUserData would help in the identification of the object.
    <p>
    NOTE: If you call this function on an FMOD_EVENT_INFOONLY event, the userdata will only be set for the FMOD_EVENT_INFOONLY event, not all of the event's instances.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    Event::getUserData
]
*/
FMOD_RESULT F_API FMOD_Event_SetUserData(FMOD_EVENT *event, void *userdata)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the Event::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the Event::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    Event::setUserData
]
*/
FMOD_RESULT F_API FMOD_Event_GetUserData(FMOD_EVENT *event, void **userdata)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_Event_GetMemoryInfo(FMOD_EVENT *event, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::Event *_event = (FMOD::Event *)event;

    if (!_event)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _event->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve information about this event parameter.

	[PARAMETERS]
    'index'      Address of a variable to receive the event parameters index into the parent event.
    'name'       Address of a variable to receive the event parameter name.
 
	[RETURN_VALUE]

	[REMARKS]
    Mainly used for display purposes, this function returns a pointer to memory containing the event's name.  Do not modify or try to free this memory.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::getRange
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetInfo(FMOD_EVENTPARAMETER *eventparameter, int *index, char **name)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getInfo(index, name);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the minimum and maximum values for this event parameter.

	[PARAMETERS]
    'rangemin'      Address of variable to receive the minimum value allowed for this EventParameter.
    'rangemax'      Address of variable to receive the maximum value allowed for this EventParameter.
 
	[RETURN_VALUE]

	[REMARKS]
    This parameter is defined by the sound designer, and usually has a logical meaning, such as RPM for a car engine for example.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::setValue
    EventParameter::getValue
    EventParameter::getInfo
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetRange(FMOD_EVENTPARAMETER *eventparameter, float *rangemin, float *rangemax)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getRange(rangemin, rangemax);
}


/*
[API]
[
	[DESCRIPTION]
    Set the 'value' of this parameter.

	[PARAMETERS]
    'value'      Value to set this parameter to.  Note! Must lie in the range described by EventParameter::getRange.
 
	[RETURN_VALUE]

	[REMARKS]
    This parameter is defined by the sound designer, and has a minimum and maximum value.  It usually has a logical meaning, such as RPM for a car engine for example.<br>
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::getValue
    EventParameter::getRange
]
*/
FMOD_RESULT F_API FMOD_EventParameter_SetValue(FMOD_EVENTPARAMETER *eventparameter, float value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->setValue(value);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieve the current value of this parameter.

	[PARAMETERS]
    'value'      Address of variable to receive the parameter value.
 
	[RETURN_VALUE]

	[REMARKS]
    This parameter is defined by the sound designer, and has a minimum and maximum value.  It usually has a logical meaning, such as RPM for a car engine for example.<br>
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::setValue
    EventParameter::getRange
    EventParameter::getInfo
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetValue(FMOD_EVENTPARAMETER *eventparameter, float *value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getValue(value);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the velocity of a parameter.  In most cases the velocity of a parameter will be 0, unless it is a time based event.

	[PARAMETERS]
    'velocity'  Units per second.  If the min and max range of a parameter is 0 to 100 for example, setting velocity to 1.0 will make the parameter start moving and it would take 100 seconds to move from the min to the max if so set.
 
	[RETURN_VALUE]

	[REMARKS]
    Note that currently setting the velocity of an event parameter will set the velocity for all instances of this event.
    This value is normally set by the sound designer but may be used if the programmer wishes to pause or speed up / slow down the parameter movement.
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::getVelocity
]
*/
FMOD_RESULT F_API FMOD_EventParameter_SetVelocity(FMOD_EVENTPARAMETER *eventparameter, float value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->setVelocity(value);
}


/*
[API]
[
	[DESCRIPTION]
    Receieves the velocity of an event.

	[PARAMETERS]
    'velocity'  Address of a variable to receive the velocity for this event.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::setVelocity
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetVelocity(FMOD_EVENTPARAMETER *eventparameter, float *value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getVelocity(value);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the seek velocity of a parameter.  

	[PARAMETERS]
    'seekspeed'  Units per second, similar to velocity. With the exception that a seek speed of 0 indicates instanteous seek 
 
	[RETURN_VALUE]

	[REMARKS]
    Note that currently setting the velocity of an event parameter will set the velocity for all instances of this event.
    This value is normally set by the sound designer but may be used if the programmer wishes to vary it.
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::getSeekSpeed
]
*/
FMOD_RESULT F_API FMOD_EventParameter_SetSeekSpeed(FMOD_EVENTPARAMETER *eventparameter, float value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->setSeekSpeed(value);
}


/*
[API]
[
	[DESCRIPTION]
    Receieves the seek velocity of an event.

	[PARAMETERS]
    'seekvelocity'  Address of a variable to receive the seek velocity for this event.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::setSeekSpeed
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetSeekSpeed(FMOD_EVENTPARAMETER *eventparameter, float *value)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getSeekSpeed(value);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventParameter object will store internally.  Can be retrieved with EventParameter::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventParameter object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventParameter::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventParameter::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventParameter_SetUserData(FMOD_EVENTPARAMETER *eventparameter, void *userdata)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventParameter::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventParameter::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventParameter::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetUserData(FMOD_EVENTPARAMETER *eventparameter, void **userdata)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getUserData(userdata);
}


/*
[API]
[
	[DESCRIPTION]
    Triggers a keyoff on an event parameter that has sustain points in it.  If an event parameter is currently sustaining on a sustain point,
    triggering a keyoff will release it and allow the parameter to continue.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    Keyoffs can be triggered in advance of a sustain point being reached, so that they continue past the sustain point ahead of time.
    <br>
    Attempting to use this function on an FMOD_EVENT_INFOONLY event will cause an FMOD_ERR_INVALID_HANDLE error to be returned.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3

	[SEE_ALSO]
    EventParameter::setVelocity
    EventParameter::getVelocity
]
*/
FMOD_RESULT F_API FMOD_EventParameter_KeyOff(FMOD_EVENTPARAMETER *eventparameter)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->keyOff();
}


/*
[API]
[
    [DESCRIPTION]
    Turn off automation for a parameter.  This is only relevant to automatic parameters such as (distance), (event angle), (listener angle) within FMOD Designer.

    [PARAMETERS]
    'disable'       When true, FMOD stops automatically updating parameters, allowing the user to set it manually.  When false, the parameter updates automatically (default behaviour).

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventParameter_DisableAutomation(FMOD_EVENTPARAMETER *eventparameter, FMOD_BOOL disable)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->disableAutomation(disable ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventParameter_GetMemoryInfo(FMOD_EVENTPARAMETER *eventparameter, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventParameter *_eventparameter = (FMOD::EventParameter *)eventparameter;

    if (!_eventparameter)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventparameter->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
	[DESCRIPTION]
    Release memory for an event reverb object.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]
    This will release this event reverb object.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventSystem::getReverbPreset
    EventSystem::getReverbPresetByIndex
]
*/
FMOD_RESULT F_API FMOD_EventReverb_Release(FMOD_EVENTREVERB *eventreverb)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->release();
}


/*
[API]
[
	[DESCRIPTION]
    Sets the 3D attributes of the event 3D reverb object

	[PARAMETERS]
    'position'      pointer to a vector in 3D space where the reverb is centred
    'mindistance'   radius within which the reverb has full effect
    'maxdistance'   radius outside of which the reverb has zero effect
 
	[RETURN_VALUE]

	[REMARKS]
    The 3D reverb object is a sphere having 3D attributes (position, minimum distance, maximum distance) and reverb properties.<br>
    The properties and 3D attributes of all reverb objects collectively determine, along with the listener's position, the settings of and input gains into a single 3D reverb DSP.<br>
    Please note that this only applies to software channels. When the listener is within the sphere of effect of one or more 3d reverbs, the listener's 3D reverb properties are
    a weighted combination of such 3d reverbs. When the listener is outside all of the reverbs, the 3D reverb setting is set to the default ambient reverb setting.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::get3DAttributes
]
*/
FMOD_RESULT F_API FMOD_EventReverb_Set3DAttributes(FMOD_EVENTREVERB *eventreverb, const FMOD_VECTOR *position, float mindistance, float maxdistance)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->set3DAttributes(position, mindistance, maxdistance);
}


/*
[API]
[
	[DESCRIPTION]
    Gets the 3D attributes of the event 3D reverb object

	[PARAMETERS]
    'position'      pointer to a vector in 3D space where the reverb is centred
    'mindistance'   radius within which the reverb has full effect
    'maxdistance'   radius outside of which the reverb has zero effect
 
	[RETURN_VALUE]

	[REMARKS]
    The 3D reverb object is a sphere having 3D attributes (position, minimum distance, maximum distance) and reverb properties.<br>
    The properties and 3D attributes of all reverb objects collectively determine, along with the listener's position, the settings of and input gains into a single 3D reverb DSP.<br>
    Please note that this only applies to software channels. When the listener is within the sphere of effect of one or more 3d reverbs, the listener's 3D reverb properties are
    a weighted combination of such 3d reverbs. When the listener is outside all of the reverbs, the 3D reverb setting is set to the default ambient reverb setting.<br>

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::set3DAttributes
]
*/
FMOD_RESULT F_API FMOD_EventReverb_Get3DAttributes(FMOD_EVENTREVERB *eventreverb, FMOD_VECTOR *position, float *mindistance, float *maxdistance)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->get3DAttributes(position, mindistance, maxdistance);
}


/*
[API]
[
	[DESCRIPTION]
    Sets the reverb properties for this event 3d reverb object.

	[PARAMETERS]
    'props'      Pointer to a FMOD_REVERB_PROPERTIES structure definition.
 
	[RETURN_VALUE]

	[REMARKS]
    EventSystem::getReverbPreset and EventSystem::getReverbPresetByIndex can be used to retrieve sound designer defined presets, or it can be set programmatically.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::getProperties
    FMOD_REVERB_PROPERTIES
    EventSystem::getReverbPreset
    EventSystem::getReverbPresetByIndex
    EventSystem::createReverb
]
*/
FMOD_RESULT F_API FMOD_EventReverb_SetProperties(FMOD_EVENTREVERB *eventreverb, const FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->setProperties(props);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the current reverb properties for this event 3d reverb object.

	[PARAMETERS]
    'props'      Address of a variable to receive the FMOD_REVERB_PROPERTIES information.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::setProperties
    FMOD_REVERB_PROPERTIES
]
*/
FMOD_RESULT F_API FMOD_EventReverb_GetProperties(FMOD_EVENTREVERB *eventreverb, FMOD_REVERB_PROPERTIES *props)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->getProperties(props);
}


/*
[API]
[
	[DESCRIPTION]
    Disables or enables a reverb object so that it does or does not contribute to the 3d scene.

    [PARAMETERS]
    'active'    true = active, false = not active.  Default = true.

	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::getActive
    EventSystem::createReverb
]
*/
FMOD_RESULT F_API FMOD_EventReverb_SetActive(FMOD_EVENTREVERB *eventreverb, FMOD_BOOL active)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->setActive(active ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves the active state of the reverb object.

    [PARAMETERS]
    'active'    Address of a variable to receive the current active state of the reverb object.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    EventReverb::setActive
    EventSystem::createReverb
]
*/
FMOD_RESULT F_API FMOD_EventReverb_GetActive(FMOD_EVENTREVERB *eventreverb, FMOD_BOOL *active)
{
    FMOD_RESULT result;
    bool active2;
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _eventreverb->getActive(&active2);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = active2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventReverb object will store internally.  Can be retrieved with EventReverb::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventReverb object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventReverb::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventReverb::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventReverb_SetUserData(FMOD_EVENTREVERB *eventreverb, void *userdata)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventReverb::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventReverb::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventReverb::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventReverb_GetUserData(FMOD_EVENTREVERB *eventreverb, void **userdata)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventReverb_GetMemoryInfo(FMOD_EVENTREVERB *eventreverb, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventReverb *_eventreverb = (FMOD::EventReverb *)eventreverb;

    if (!_eventreverb)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventreverb->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
    [DESCRIPTION]
    Release memory for an EventQueue object and all EventQueueEntry objects that it contains.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
    This function will stop all playing events in the queue immediately and call EventQueueEntry::release on all EventQueueEntries before releasing the EventQueue itself.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::createEventQueue
    EventQueueEntry::release
]
*/
FMOD_RESULT F_API FMOD_EventQueue_Release(FMOD_EVENTQUEUE *eventqueue)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->release();
}


/*
[API]
[
    [DESCRIPTION]
    Add an EventQueueEntry to this EventQueue.

    [PARAMETERS]
    'entry'                 The EventQueueEntry to add to this EventQueue
    'allow_duplicates'      If TRUE, multiple entries for the same event will be allowed. If FALSE, only one entry for any given event will be allowed at one time - if you try to add an entry for an event that is already represented in the queue then this function will fail.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::createEventQueueEntry
    EventQueue::remove
]
*/
FMOD_RESULT F_API FMOD_EventQueue_Add(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTQUEUEENTRY *entry, FMOD_BOOL allow_duplicates)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->add((FMOD::EventQueueEntry *)entry, allow_duplicates ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Remove the specified EventQueueEntry from this EventQueue. This function also releases the memory for the specified EventQueueEntry.

    [PARAMETERS]
    'entry'         The EventQueueEntry to remove from this EventQueue.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::removeHead
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueue_Remove(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTQUEUEENTRY *entry)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->remove((FMOD::EventQueueEntry *)entry);
}


/*
[API]
[
    [DESCRIPTION]
    Remove the first EventQueueEntry in this EventQueue. This function also releases the memory for the EventQueueEntry.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::remove
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueue_RemoveHead(FMOD_EVENTQUEUE *eventqueue)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->removeHead();
}


/*
[API]
[
    [DESCRIPTION]
    Remove all EventQueueEntries from this EventQueue. This function also releases the memory for all EventQueueEntries.

    [PARAMETERS]
    'stopallevents'         If TRUE, stop all playing events that were started by this queue. If FALSE, any events played from this queue will continue to play to completion after this queue has been cleared

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::remove
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueue_Clear(FMOD_EVENTQUEUE *eventqueue, FMOD_BOOL stopallevents)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->clear(stopallevents ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve a pointer to the first EventQueueEntry in this EventQueue. Use this function in conjunction with EventQueue::findNextEntry to iterate through the entries in this EventQueue.

    [PARAMETERS]
    'entry'             Address of a pointer to receive a pointer to an EventQueueEntry object

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::findNextEntry
]
*/
FMOD_RESULT F_API FMOD_EventQueue_FindFirstEntry(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTQUEUEENTRY **entry)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->findFirstEntry((FMOD::EventQueueEntry **)entry);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve a pointer to the next EventQueueEntry in this EventQueue. Use this function in conjunction with EventQueue::findFirstEntry to iterate through the entries in this EventQueue.

    [PARAMETERS]
    'entry'             Address of a pointer to receive a pointer to an EventQueueEntry object. When this function is called, entry must point to a valid EventQueueEntry. Use EventQueue::findFirstEntry to retrieve a valid EventQueueEntry.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::findFirstEntry
]
*/
FMOD_RESULT F_API FMOD_EventQueue_FindNextEntry(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTQUEUEENTRY **entry)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->findNextEntry((FMOD::EventQueueEntry **)entry);
}


/*
[API]
[
    [DESCRIPTION]
    Pause or unpause this EventQueue. When an EventQueue is paused, any events currently playing from this queue will be paused and no new events will be played.

    [PARAMETERS]
    'paused'            If TRUE, this EventQueue will be paused. If FALSE, this EventQueue will be unpaused

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::getPaused
]
*/
FMOD_RESULT F_API FMOD_EventQueue_SetPaused(FMOD_EVENTQUEUE *eventqueue, FMOD_BOOL paused)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->setPaused(paused ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Get the paused state of this EventQueue.

    [PARAMETERS]
    'paused'            Address of a bool to receive the paused state of this EventQueue.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::setPaused
]
*/
FMOD_RESULT F_API FMOD_EventQueue_GetPaused(FMOD_EVENTQUEUE *eventqueue, FMOD_BOOL *paused)
{
    FMOD_RESULT result;
    bool paused2;
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _eventqueue->getPaused(&paused2);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = paused2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
    [DESCRIPTION]
    Include an EventCategory to duck when events are playing from this EventQueue.

    [PARAMETERS]
    'category'          The EventCategory to duck when events are playing from this queue
    'ducked_volume'     The volume to duck the category down to (0.0 -> 1.0)
    'unducked_volume'   The volume to unduck the category to when no events are playing from this queue (0.0 -> 1.0)
    'duck_time'         The time in milliseconds over which the category's current volume will be faded down towards the specified ducked_volume
    'unduck_time'       The time in milliseconds over which the category's current volume will be faded up towards the specified unducked_volume

    [RETURN_VALUE]

    [REMARKS]
    Use this function implement "ducking". For example, you may want to temporarily bring down the volume of your background music when a character is talking. You can use this function to specify that the "music" category be ducked by a specified amount whenever something is playing on this EventQueue.<br>
    Use the "duck_time" and "unduck_time" to specify how fast you want the category to duck and un-duck e.g. shorter "duck_time" will make the background music duck aggressively as soon as someone talks; longer "unduck_time" will keep the music low for a little while after the talking has stopped.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::excludeDuckingCategory
]
*/
FMOD_RESULT F_API FMOD_EventQueue_IncludeDuckingCategory(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTCATEGORY *category, float ducked_volume, float unducked_volume, unsigned int duck_time, unsigned int unduck_time)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->includeDuckingCategory((FMOD::EventCategory *)category, ducked_volume, unducked_volume, duck_time, unduck_time);
}


/*
[API]
[
    [DESCRIPTION]
    Exclude an EventCategory from ducking when events are playing from this EventQueue.

    [PARAMETERS]
    'category'          The category to exclude from ducking when events are playing from this queue

    [RETURN_VALUE]

    [REMARKS]
    NOTE: This function is currently unimplemented.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::includeDuckingCategory
]
*/
FMOD_RESULT F_API FMOD_EventQueue_ExcludeDuckingCategory(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTCATEGORY *category)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->excludeDuckingCategory((FMOD::EventCategory *)category);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a callback so that when certain event queue behaviours happen, they can be caught by the user.

	[PARAMETERS]
    'callback'              Pointer to a callback to be called by FMOD.
    'callbackuserdata'      User data pointer to be passed to callback.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_EVENTQUEUE_CALLBACK
    FMOD_EVENTQUEUE_CALLBACKTYPE
]
*/
FMOD_RESULT F_API FMOD_EventQueue_SetCallback(FMOD_EVENTQUEUE *eventqueue, FMOD_EVENTQUEUE_CALLBACK callback, void *callbackuserdata)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->setCallback(callback, callbackuserdata);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventQueue object will store internally.  Can be retrieved with EventQueue::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventQueue object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventQueue::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventQueue_SetUserData(FMOD_EVENTQUEUE *eventqueue, void *userdata)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventQueue::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventQueue::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueue::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventQueue_GetUserData(FMOD_EVENTQUEUE *eventqueue, void **userdata)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Dump information about this EventQueue to the debug log.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_EventQueue_Dump(FMOD_EVENTQUEUE *eventqueue)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->dump();
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventQueue_GetMemoryInfo(FMOD_EVENTQUEUE *eventqueue, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventQueue *_eventqueue = (FMOD::EventQueue *)eventqueue;

    if (!_eventqueue)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueue->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
    [DESCRIPTION]
    Release this event queue entry and all associated memory. If this event queue entry is in an event queue, it will be removed from the event queue before it is released.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventSystem::createEventQueueEntry
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_Release(FMOD_EVENTQUEUEENTRY *eventqueueentry)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->release();
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve a handle to the event that is associated with this event queue entry. Note: This handle will be the same FMOD_EVENT_INFOONLY event handle that was passed to EventSystem::createEventQueueEntry.

    [PARAMETERS]
    'infoonlyevent'         Address of an event handle that receives the FMOD_EVENT_INFOONLY event handle associated with this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getRealEvent
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetInfoOnlyEvent(FMOD_EVENTQUEUEENTRY *eventqueueentry, FMOD_EVENT **infoonlyevent)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getInfoOnlyEvent((FMOD::Event **)infoonlyevent);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve a handle to the playing event that is associated with this event queue entry. This handle will be a valid event instance handle of the playing event, not an FMOD_EVENT_INFOONLY handle. If the event is not currently playing, 0 will be retruned.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getInfoOnlyEvent
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetRealEvent(FMOD_EVENTQUEUEENTRY *eventqueueentry, FMOD_EVENT **realevent)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getRealEvent((FMOD::Event **)realevent);
}


/*
[API]
[
    [DESCRIPTION]
    Set the priority of this event queue entry. This determines where this entry will be inserted when it is added to an event queue. Call this function before adding this entry to an event queue.

    [PARAMETERS]
    'priority'          The priority of this entry 0 = lowest = end of the queue, 255 = highest = start of the queue

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getPriority
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetPriority(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned char priority)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setPriority(priority);
}


/*
[API]
[
    [DESCRIPTION]
    Get the priority of this event queue entry.

    [PARAMETERS]
    'priority'          Address of a variable to receive the priority of this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::setPriority
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetPriority(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned char *priority)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getPriority(priority);
}


/*
[API]
[
    [DESCRIPTION]
    Set an expiry time for this event queue entry. If this entry sits in the queue for longer than the expiry time without playing then it will expire and be removed from the queue.

    [PARAMETERS]
    'expirytime'            Expiry time in milliseconds. Example: 2000 = entry will be removed if it hasn't played within 2 seconds

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getExpiryTime
    EventQueue::add
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetExpiryTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned int expirytime)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setExpiryTime(expirytime);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve the expiry time for this event queue entry.

    [PARAMETERS]
    'expirytime'            Address of a variable to receive the expiry time (in milliseconds) of this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, XBox, Xbox360, PlayStation 2, GameCube, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::setExpiryTime
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetExpiryTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned int *expirytime)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getExpiryTime(expirytime);
}


/*
[API]
[
    [DESCRIPTION]
    Set a delay time for this event queue entry. Setting a delay time for an entry allows you to delay event playback when an entry reaches the head of the queue.

    [PARAMETERS]
    'delay'             Time in milliseconds to delay event playback when this entry reaches the head of the queue. Example: 1500 = event playback will start 1.5 seconds after this entry reaches the head of the queue

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getDelayTime
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetDelayTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned int delay)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setDelayTime(delay);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve the delay time for this event queue entry.

    [PARAMETERS]
    'delay'            Address of a variable to receive the delay time (in milliseconds) of this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::setDelayTime
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetDelayTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned int *delay)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getDelayTime(delay);
}


/*
[API]
[
    [DESCRIPTION]
    Set the interrupt flag for this event queue entry. If an entry with the interrupt flag set is added to a queue then it will stop the currently playing event and play immediately.

    [PARAMETERS]
    'interrupt'         If TRUE, this entry will interrupt the queue when added. If FALSE, this entry will be added to the queue as normal

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getInterrupt
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetInterrupt(FMOD_EVENTQUEUEENTRY *eventqueueentry, FMOD_BOOL interrupt)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setInterrupt(interrupt ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve the interrupt flag for this event queue entry.

    [PARAMETERS]
    'interrupt'         Address of a variable to receive the interrupt flag of this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getInterrupt
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetInterrupt(FMOD_EVENTQUEUEENTRY *eventqueueentry, FMOD_BOOL *interrupt)
{
    FMOD_RESULT result;
    bool interrupt2;
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _eventqueueentry->getInterrupt(&interrupt2);
    if (result == FMOD_OK)
    {
        if (interrupt)
        {
            *interrupt = interrupt2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
    [DESCRIPTION]
    Set a crossfade time for this event queue entry. NOTE: This function is currently unimplemented.

    [PARAMETERS]
    'crossfade'         Crossfade time in milliseconds

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getCrossfadeTime
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetCrossfadeTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, int crossfade)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setCrossfadeTime(crossfade);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve the crossfade time for this event queue entry.

    [PARAMETERS]
    'crossfade'         Address of a variable to receive the crossfade time of this event queue entry

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::setCrossfadeTime
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetCrossfadeTime(FMOD_EVENTQUEUEENTRY *eventqueueentry, int *crossfade)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getCrossfadeTime(crossfade);
}


/*
[API]
[
    [DESCRIPTION]
    Sets a user value that the EventQueueEntry object will store internally.  Can be retrieved with EventQueueEntry::getUserData.

    [PARAMETERS]
    'userdata'      Address of user data that the user wishes stored within the EventQueueEntry object.

    [RETURN_VALUE]

    [REMARKS]
    This function is primarily used in case the user wishes to 'attach' data to an FMOD object.<br>
    It can be useful if an FMOD callback passes an object of this type as a parameter, and the user does not know which object it is (if many of these types of objects exist).  Using EventQueueEntry::getUserData would help in the identification of the object.
    
    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::getUserData
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_SetUserData(FMOD_EVENTQUEUEENTRY *eventqueueentry, void *userdata)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->setUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the user value that that was set by calling the EventQueueEntry::setUserData function.

    [PARAMETERS]
    'userdata'  Address of a pointer that receives the data specified with the EventQueueEntry::setUserData function.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    EventQueueEntry::setUserData
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetUserData(FMOD_EVENTQUEUEENTRY *eventqueueentry, void **userdata)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getUserData(userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_EventQueueEntry_GetMemoryInfo(FMOD_EVENTQUEUEENTRY *eventqueueentry, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::EventQueueEntry *_eventqueueentry = (FMOD::EventQueueEntry *)eventqueueentry;

    if (!_eventqueueentry)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _eventqueueentry->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
    [DESCRIPTION]
	Resets the music system.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
	This function stops all playing sounds within the music system and clears all active cues.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_Reset(FMOD_MUSICSYSTEM *musicsystem)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->reset();
}


/*
[API]
[
    [DESCRIPTION]
    Sets the overall volume of the music system.

	[PARAMETERS]
    'volume'        Volume level of the music system.  0.0 = silent, 1.0 = full volume (default).

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::getVolume
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetVolume(FMOD_MUSICSYSTEM *musicsystem, float volume)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setVolume(volume);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the overall volume of the music system.

	[PARAMETERS]
    'volume'        Address of a variable to receive the current volume level of the music system.  0.0 = silent, 1.0 = full volume (default).

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::setVolume
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetVolume(FMOD_MUSICSYSTEM *musicsystem, float *volume)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getVolume(volume);
}


/*
[API]
[
    [DESCRIPTION]
    Sets the reverb properties of the music system.

    [PARAMETERS]
    'prop'	    Address of an FMOD_REVERB_CHANNELPROPERTIES structure which defines the reverb's attributes.

    [RETURN_VALUE]

    [REMARKS]
    The ConnectionPoint member will be ignored.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::getReverbProperties
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetReverbProperties(FMOD_MUSICSYSTEM *musicsystem, const FMOD_REVERB_CHANNELPROPERTIES *props)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setReverbProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
    Gets the reverb properties of the music system.

    [PARAMETERS]
    'prop'     Address of an FMOD_REVERB_CHANNELPROPERTIES structure that receives the reverb's attributes.

    [RETURN_VALUE]

    [REMARKS]
    The ConnectionPoint member is always NULL.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::setReverbProperties
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetReverbProperties(FMOD_MUSICSYSTEM *musicsystem, FMOD_REVERB_CHANNELPROPERTIES *props)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getReverbProperties(props);
}


/*
[API]
[
    [DESCRIPTION]
	Pauses or unpauses the music system.

    [PARAMETERS]
    'paused'        Paused state of the music system.  true = paused, false = unpaused.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::getPaused
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetPaused(FMOD_MUSICSYSTEM *musicsystem, FMOD_BOOL paused)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setPaused(paused ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
	Retrieves the paused state of the music system.

    [PARAMETERS]
    'paused'        Address of a variable to receive the paused state of the music system.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::setPaused
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetPaused(FMOD_MUSICSYSTEM *musicsystem, FMOD_BOOL *paused)
{
    FMOD_RESULT result;
    bool paused2;
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _musicsystem->getPaused(&paused2);
    if (result == FMOD_OK)
    {
        if (paused)
        {
            *paused = paused2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
    [DESCRIPTION]
    Mutes or unmutes the music system.

    [PARAMETERS]
    'mute'        Mute state of the music system.  true = muted, false = unmuted.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::getMute
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetMute(FMOD_MUSICSYSTEM *musicsystem, FMOD_BOOL mute)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setMute(mute ? true : false);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieves the mute state of the music system.

    [PARAMETERS]
    'mute'        Address of a variable to receive the mute state of the music system.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::setMute
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetMute(FMOD_MUSICSYSTEM *musicsystem, FMOD_BOOL *mute)
{
    FMOD_RESULT result;
    bool mute2;
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _musicsystem->getMute(&mute2);
    if (result == FMOD_OK)
    {
        if (mute)
        {
            *mute = mute2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
	[DESCRIPTION]
    Retrieves information about the music system.

	[PARAMETERS]
    'info'      Address of an FMOD_MUSIC_INFO structure to receive music system information.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_MUSIC_INFO
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetInfo(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_INFO *info)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getInfo(info);
}


/*
[API]
[
    [DESCRIPTION]
	Triggers an instantaneous cue.

    [PARAMETERS]
    'id'        The unique identifier for the cue.

    [RETURN_VALUE]

    [REMARKS]
	This is a convenience function for triggering cues. The lifespan of the cue within the music system is
	instantaneous. This function is most useful for triggering musical stings. For a longer musical event
	MusicSystem::prepareCue can be used to obtain a MusicPrompt object to control the lifespan of a cue.<br />
	<br />
	This function is equivalent to calling MusicSystem::prepareCue followed immediately by
    MusicPrompt::begin and MusicPrompt::end.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::prepareCue
	MusicPrompt::begin
	MusicPrompt::end
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_PromptCue(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_CUE_ID id)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->promptCue(id);
}


/*
[API]
[
    [DESCRIPTION]
	Prepares a music prompt for the given cue.

    [PARAMETERS]
	'id'            The unique identifier for the cue.
	'prompt'        Address of a variable to receive the prompt object.

    [RETURN_VALUE]

    [REMARKS]
	This function can be used to obtain a MusicPrompt object to trigger and control the lifespan of a cue.
	MusicPrompt::begin and MusicPrompt::end can then be called to control the cue.<br />
    <br />
    <b>Note!</b> This function allocates memory for the MusicPrompt object.
    MusicPrompt::release must be called to free this memory.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    MusicSystem::promptCue
	MusicPrompt::begin
	MusicPrompt::end
    MusicPrompt::release
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_PrepareCue(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_CUE_ID id, FMOD_MUSICPROMPT **prompt)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->prepareCue(id, (FMOD::MusicPrompt **)prompt);
}


/*
[API]
[
    [DESCRIPTION]
    Gets the value of a given music system parameter.

    [PARAMETERS]
	'id'               The unique identifier for the parameter.
	'parameter'        Address of a variable to receive the parameter value.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::setParameterValue
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetParameterValue(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_PARAM_ID id, float *parameter)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getParameterValue(id, parameter);
}


/*
[API]
[
    [DESCRIPTION]
	Sets the value of a given music system parameter.

    [PARAMETERS]
	'id'               The unique identifier for the parameter.
	'parameter'        The value of the parameter to set.

    [RETURN_VALUE]

    [REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::getParameterValue
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetParameterValue(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_PARAM_ID id, float parameter)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setParameterValue(id, parameter);
}


/*
[API]
[
    [DESCRIPTION]
    Gets a music iterator from the music system pointing to the first cue matching the filter string.

    [PARAMETERS]
    'it'            Address of an iterator to receive the result.
	'filter'        The filter string used to match cue names. The system will look for an exact match to the cue name.

    [RETURN_VALUE]

    [REMARKS]
    If the filter string is null the iterator will point to the first cue of all cues sorted alphabetically.
    If there isn't a match the iterator will hold a null value.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MUSIC_ITERATOR
    MusicSystem::getNextCue
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetCues(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_ITERATOR *it, const char *filter)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getCues(it, filter);
}


/*
[API]
[
    [DESCRIPTION]
    Advances the iterator set by MusicSystem::getCues to the next matching cue in the music system.

    [PARAMETERS]
    'it'            Address of an iterator to receive the result. Must be the address of an iterator previously given to MusicSystem::getCues.

    [RETURN_VALUE]

    [REMARKS]
    If the filter string given to MusicSystem::getCues was null the iterator will point to the next cue of all cues sorted alphabetically.
    If there isn't a match the iterator will hold a null value.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MUSIC_ITERATOR
    MusicSystem::getCues
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetNextCue(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_ITERATOR *it)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getNextCue(it);
}


/*
[API]
[
    [DESCRIPTION]
    Gets a music iterator from the music system pointing to the first parameter matching the filter string.

    [PARAMETERS]
    'it'            Address of an iterator to receive the result.
	'filter'        The filter string used to match parameter names. The system will look for an exact match to the parameter name.

    [RETURN_VALUE]

    [REMARKS]
    If the filter string is null the iterator will point to the first parameter of all parameters sorted alphabetically.
    If there isn't a match the iterator will hold a null value.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MUSIC_ITERATOR
    MusicSystem::getNextParameter
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetParameters(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_ITERATOR *it, const char *filter)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getParameters(it, filter);
}


/*
[API]
[
    [DESCRIPTION]
    Advances the iterator set by MusicSystem::getParameters to the next matching parameter in the music system.

    [PARAMETERS]
    'it'            Address of an iterator to receive the result. Must be the address of an iterator previously given to MusicSystem::getParameters.

    [RETURN_VALUE]

    [REMARKS]
    If the filter string given to MusicSystem::getParameters was null the iterator will point to the next parameter of all parameters sorted alphabetically.
    If there isn't a match the iterator will hold a null value.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MUSIC_ITERATOR
    MusicSystem::getParameters
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetNextParameter(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_ITERATOR *it)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getNextParameter(it);
}


/*
[API]
[
	[DESCRIPTION]
    Loads sound data for the music system.

	[PARAMETERS]
    'resource'  Type of data to load.  Currently only FMOD_EVENT_RESOURCE_SAMPLES is supported.  See FMOD_EVENT_RESOURCE.
    'mode'      Only uses FMOD_EVENT_NONBLOCKING flag to determine whether to load asynchronously.

	[RETURN_VALUE]

	[REMARKS]
    Use MusicSystem::freeSoundData to unload music system sound data.<br>
    Note that if there are events still using the sound data, it will not be freed until those events have had EventGroup::freeEventData called on them as well.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    MusicSystem::freeSoundData
    EventGroup::freeEventData
    FMOD_EVENT_RESOURCE
    FMOD_EVENT_MODE
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_LoadSoundData(FMOD_MUSICSYSTEM *musicsystem, FMOD_EVENT_RESOURCE resource, FMOD_EVENT_MODE mode)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->loadSoundData(resource, mode);
}


/*
[API]
[
	[DESCRIPTION]
    Frees sound data for the music system.

	[PARAMETERS]
    'waituntilready'    If TRUE, this function will block until all pending asynchronous loads have completed before freeing the sound data. If FALSE, this function will return FMOD_ERR_NOTREADY if any asynchronous loads are pending and it will NOT free any sound data. Default = TRUE.
 
	[RETURN_VALUE]

	[REMARKS]
    Note: This function does not completely remove music data from memory, it simply frees any sounds allocated by the music system. To completely remove music data from memory, use EventSystem::unload.<br>
    Use waituntilready = false in time-critical situations to avoid blocking the main thread. Note that if FMOD_ERR_NOTREADY is returned from this function then no event data was actually freed - you will need to call this function again until it succeeds.
    <p>
    Note: Do not call this function from a music system callback!

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    MusicSystem::loadSoundData
    EventSystem::unload
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_FreeSoundData(FMOD_MUSICSYSTEM *musicsystem, FMOD_BOOL waituntilready)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->freeSoundData(waituntilready ? true : false);
}


/*
[API]
[
	[DESCRIPTION]
    Sets a callback so that when certain music behaviours happen, they can be caught by the user.

	[PARAMETERS]
    'callback'      Pointer to a callback to be called by FMOD.
    'userdata'      User data pointer to be passed to callback.
 
	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

	[SEE_ALSO]
    FMOD_MUSIC_CALLBACK
    FMOD_MUSIC_CALLBACKTYPE
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_SetCallback(FMOD_MUSICSYSTEM *musicsystem, FMOD_MUSIC_CALLBACK callback, void *userdata)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->setCallback(callback, userdata);
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_MusicSystem_GetMemoryInfo(FMOD_MUSICSYSTEM *musicsystem, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::MusicSystem *_musicsystem = (FMOD::MusicSystem *)musicsystem;

    if (!_musicsystem)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicsystem->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


/*
[API]
[
    [DESCRIPTION]
    Releases memory for a MusicPrompt object.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
    This will release this MusicPrompt object, freeing the memory it uses.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
]
*/
FMOD_RESULT F_API FMOD_MusicPrompt_Release(FMOD_MUSICPROMPT *musicprompt)
{
    FMOD::MusicPrompt *_musicprompt = (FMOD::MusicPrompt *)musicprompt;

    if (!_musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicprompt->release();
}


/*
[API]
[
    [DESCRIPTION]
	Begins a music prompt.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
	This function begins the lifespan of the music prompt object. The prompt state becomes active,
	and any associated actions are performed (e.g. a prompt obtained from
    MusicSystem::prepareCue will activate its associated cue).<br />
    <br />
    This function has no effect if the prompt is already active.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::prepareCue
]
*/
FMOD_RESULT F_API FMOD_MusicPrompt_Begin(FMOD_MUSICPROMPT *musicprompt)
{
    FMOD::MusicPrompt *_musicprompt = (FMOD::MusicPrompt *)musicprompt;

    if (!_musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicprompt->begin();
}


/*
[API]
[
    [DESCRIPTION]
	Ends a music prompt.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
	This function ends the lifespan of the music prompt object. The prompt state becomes inactive,
	and any associated actions are performed (e.g. a prompt obtained from
    MusicSystem::prepareCue will deactivate its associated cue).<br />
    <br />
    This function has no effect if the prompt is already inactive.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicSystem::prepareCue
]
*/
FMOD_RESULT F_API FMOD_MusicPrompt_End(FMOD_MUSICPROMPT *musicprompt)
{
    FMOD::MusicPrompt *_musicprompt = (FMOD::MusicPrompt *)musicprompt;

    if (!_musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicprompt->end();
}


/*
[API]
[
    [DESCRIPTION]
	Retrieves the active state of a music prompt.

    [PARAMETERS]

    [RETURN_VALUE]

    [REMARKS]
	The active state of a music prompt is controlled by MusicPrompt::begin and MusicPrompt::end.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
	MusicPrompt::begin
	MusicPrompt::end
]
*/
FMOD_RESULT F_API FMOD_MusicPrompt_IsActive(FMOD_MUSICPROMPT *musicprompt, FMOD_BOOL *active)
{
    FMOD_RESULT result;
    bool active2;
    FMOD::MusicPrompt *_musicprompt = (FMOD::MusicPrompt *)musicprompt;

    if (!_musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    result = _musicprompt->isActive(&active2);
    if (result == FMOD_OK)
    {
        if (active)
        {
            *active = active2 ? 1 : 0;
        }
    }

    return result;
}


/*
[API]
[
    [DESCRIPTION]
    Retrieve detailed memory usage information about this object.

    [PARAMETERS]
    'memorybits'            Memory usage bits for FMOD Ex. See FMOD_MEMBITS.
    'event_memorybits'      Memory usage bits for FMOD Event System. See FMOD_EVENT_MEMBITS.
    'memoryused'            Optional. Specify 0 to ignore. Address of a variable to receive how much memory is being used by this object given the specified "memorybits" and "event_memorybits".
    'memoryused_details'    Optional. Specify 0 to ignore. Address of a user-allocated FMOD_MEMORY_USAGE_DETAILS structure to be filled with detailed memory usage information about this object.

    [RETURN_VALUE]

    [REMARKS]
    See System::getMemoryInfo for more details.

    [PLATFORMS]
    Win32, Win64, Linux, Linux64, Macintosh, Xbox360, PlayStation 2, PlayStation Portable, PlayStation 3, Wii

    [SEE_ALSO]
    FMOD_MEMBITS
    FMOD_EVENT_MEMBITS
    FMOD_MEMORY_USAGE_DETAILS
    System::getMemoryInfo
]
*/
FMOD_RESULT F_API FMOD_MusicPrompt_GetMemoryInfo(FMOD_MUSICPROMPT *musicprompt, unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details)
{
    FMOD::MusicPrompt *_musicprompt = (FMOD::MusicPrompt *)musicprompt;

    if (!_musicprompt)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    return _musicprompt->getMemoryInfo(memorybits, event_memorybits, memoryused, memoryused_details);
}


