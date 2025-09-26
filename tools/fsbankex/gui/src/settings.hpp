#ifndef SETTINGS_HPP
#define SETTINGS_HPP



const char COMPANY_NAME[]                  = "FMOD";
const char APP_NAME[]                      = "FMOD SoundBank Generator";
const int  APP_VERSION_MAJOR               = 0x4;
const int  APP_VERSION_MINOR               = 0x44;
const int  APP_VERSION_REVISION            = 0x25;
const char APP_VERSION_LABEL[]             = "";

#define PROJECT_FILE_EXTENSION   "fsproj"   //project
#define PROFILE_FILE_EXTENSION   "prof"     //profile
#define SOUNDBANK_FILE_EXTENSION "fsb"      //soundbank
#define LISTFILE_FILE_EXTENSION  "lst"      //lst file from Designer

#define FLOATING_PROPERTY_EDITOR   1
#define FLOATING_NOTIFICATION_AREA 0

#define ENABLE_SEARCH_FIELD 0  //not yet implemented
#define AUTO_EXPAND_INTERLEAVED 1

#define PROFILE_SELECTOR 0 //not yet implemented

#define SUPPORT_LOGGING 1
#define COPY_QSTRINGS 1 //make copies of the string in data model when generating a build context


#endif //SETTINGS_HPP