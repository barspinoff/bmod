#ifndef UTILITY_CLASSES_HPP
#define UTILITY_CLASSES_HPP

#include "fsbank.h"
#include "fmod.h" //for FMOD_SOUND_FORMAT


#include <QString>
#include <QMap>

namespace FMOD
{
    class System;
}

class QString;


namespace FSBANK
{
    template <class Ty>
    struct Singleton
    {
        static Ty& instance()
        {
            static Ty sInstance;
            return sInstance;
        }
    };
        

    /*
        The System class is the interface to QSettings. It stores and retrieves directories and values
        set by the user. It will return the default value if a QSetting entry doesn't currently exist.
    */
    class System : public Singleton<System>
    {
    public:
        QString getBankDir()    { return getOutputDir(BANK_NAME); }
        QString getCacheDir()   { return getOutputDir(CACHE_NAME); }
        QString getProfileDir() { return getOutputDir(PROFILE_NAME); }
        QString getImportDir()  { return getInputDir(LISTFILE_NAME); }
        QString getSourceDir()  { return getInputDir(SOURCE_NAME); }

        int getThreadCount() { return getValue(THREAD_COUNT); }
        bool getGenerateCodeHeader() { return getValue(GENERATE_CODE_HEADER) != 0; }

        void    setBankDir(const QString& path)    { setDir(BANK_NAME, path); }
        void    setCacheDir(const QString& path)   { setDir(CACHE_NAME, path); }
        void    setProfileDir(const QString& path) { setDir(PROFILE_NAME, path); }
        void    setImportDir(const QString& path)  { setDir(LISTFILE_NAME, path); }
        void    setSourceDir(const QString& path)  { setDir(SOURCE_NAME, path); }
        
        void setThreadCount(int value) { return setValue(THREAD_COUNT, value); }
        void setGenerateCodeHeader(bool generateCodeHeader) { return setValue(GENERATE_CODE_HEADER, generateCodeHeader ? 1 : 0); }
        void finalizeSettings() const;

    private:
        QString getDefaultOutputDir();
        QString getDir(const char *name);
        QString getInputDir(const char *name) { return getDir(name); }
        QString getOutputDir(const char *name);
        void    setDir(const char *name, const QString& path);


        int     getDefaultValue(const char *name);
        int     getValue(const char *name);
        void    setValue(const char *name, int value);

        void finalizeDirectories() const;
        void finalizeValues() const;

        static const char BANK_NAME[];
        static const char CACHE_NAME[];
        static const char PROFILE_NAME[];
        static const char LISTFILE_NAME[];
        static const char SOURCE_NAME[];
        static const char THREAD_COUNT[];
        static const char GENERATE_CODE_HEADER[];

        QMap<QString, QString> mDirMap;
        QMap<QString, int> mValueMap;
    };

    class SoundFileValidator : public Singleton<SoundFileValidator>
    {
    public:
        SoundFileValidator();
        bool isValid(const QString& path, int *samplerate = NULL, int *channelCount = NULL, int *lengthMs = NULL, FMOD_SOUND_FORMAT *format = 0);
        void allowFSB(bool allow) { mAllowFSB = allow; }

    private:
        FMOD::System *mSystem;
        bool mAllowFSB;
    };


    template <typename T_Enum>
    class Flags
    {
    public:
        Flags() : mFlags(0) { } //initialize flags to zero
        Flags(const Flags& other) : mFlags(other.mFlags) { }
        Flags(T_Enum flags) : mFlags() { add(flags); }

        inline bool get(const T_Enum flag) const { return (mFlags & flag) != 0; }
        inline void set(const T_Enum flag, bool on) { on ? add(flag) : remove(flag); }
        inline void add(const T_Enum flag)    { mFlags |= flag; }
        inline void remove(const T_Enum flag) { mFlags &= ~flag; }
        inline void toggle(const T_Enum flag) { mFlags ^= flag; }
        

        inline void mask(const T_Enum mask) { mFlags &= mask; }

        inline Flags<T_Enum> getInverse(const T_Enum mask) { return ~mFlags; }
        operator T_Enum() const { return mFlags; }
    private:
        T_Enum mFlags;
    };


    struct BuildFlags : public Flags<FSBANK_BUILDFLAGS>
    {
        inline void setDisableSyncPoints(bool value)   { set(FSBANK_BUILD_DISABLESYNCPOINTS, value); }
        inline void setOptimizeSampleRate(bool value)  { set(FSBANK_BUILD_OPTIMIZESAMPLERATE, value); }
        inline void setDontLoop(bool value)            { set(FSBANK_BUILD_DONTLOOP, value); }
        inline void setXMAFilterHiFreq(bool value)     { set(FSBANK_BUILD_FILTERHIGHFREQ, value); }
        inline void setXMADisableSeeking(bool value)   { set(FSBANK_BUILD_DISABLESEEKING, value); }
        inline void setDontInterleave(bool value)      { set(FSBANK_BUILD_DONTINTERLEAVE, value); }
        inline void setFSB4BasicHeaders(bool value)    { set(FSBANK_BUILD_FSB4_USEBASICHEADERS, value); }
        
        inline bool getDisableSyncPoints()      const { return get(FSBANK_BUILD_DISABLESYNCPOINTS); }
        inline bool getOptimizeSampleRate()     const { return get(FSBANK_BUILD_OPTIMIZESAMPLERATE); }
        inline bool getDontLoop()               const { return get(FSBANK_BUILD_DONTLOOP); }
        inline bool getXMAFilterHiFreq()        const { return get(FSBANK_BUILD_FILTERHIGHFREQ); }
        inline bool getXMADisableSeeking()      const { return get(FSBANK_BUILD_DISABLESEEKING); }
        inline bool getDontInterleave()         const { return get(FSBANK_BUILD_DONTINTERLEAVE); }
        inline bool getFSB5DontEmbedFileNames() const { return get(FSBANK_BUILD_FSB5_DONTWRITENAMES); }
    };

    typedef FSBANK_SPEAKERMAP SpeakerMap;

} //FSBANK

#endif //UTILITY_CLASSES_HPP