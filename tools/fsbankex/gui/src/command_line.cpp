#include "command_line.hpp"

#include "sound_bank.hpp"
#include "build_system.hpp"
#include "logger.hpp"

#include <QThread>



namespace FSBANK
{

    /*
    Sleeper
    -------
        In Qt's infinite wisdom they don't expose sleep to the main thread so people don't
        lock up the gui, we need to sleep the main thread in commandline mode so this hack
        allows access to their cross platform sleep function.
    */
    struct Sleeper : private QThread
    {
        static void sleep_ms(unsigned long ms) { QThread::msleep(ms); }
    };

    /*
        Functions used by command line.
    */
    bool convertToInt(const QString& str, int min, int max, int *val)
    {
        bool converted = false;
        *val = str.toInt(&converted);
        if (!converted)
        {
            PRINT_ERR( "could not convert '%s' to int", str.toAscii().constData() );
            return false;
        }

        if((*val) < min || max < (*val))
        {
            PRINT_DEBUG( "%d is outside the bounds [%d, %d]", *val, min, max );
            *val = (*val) > max ? max : (*val);
            *val = (*val) < min ? min : (*val);
            PRINT_WARN( "value changed to %d", *val );
        }
        return true;
    }

    bool stringToVerbosity(const QString& str, Logger::OUTPUTPRIORITY *priority)
    {
        if (!str.compare("debug", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_DEBUG;
        }
        else if (!str.compare("info", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_INFO;
        }
        else if (!str.compare("message", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_MESSAGE;
        }
        else if (!str.compare("warning", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_WARNING;
        }
        else if (!str.compare("error", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_ERROR;
        }
        else if (!str.compare("silent", Qt::CaseInsensitive))
        {
            *priority = Logger::OUTPUTPRIORITY_SILENT;
        }
        else
        {
            PRINT_ERR("unrecognised verbosity parameter '%s'", str.toAscii().constData());
            return false;
        }
        return true;
    }


/*
    PARAMS - design rationale

    There are many benifits to this system:
    1/ seperates the param definitions from the processing of command line arguments
    2/ keeps actual param description tightly coupled with the implementation.
    3/ simplifies the process of adding new command line parameters


    usage:
    PARAM( <identifier> , <description> )
    {
        //body - do stuff here
        return true;
    }

    There are two args passed into the body of the function, (SoundBank *fsb, QString value)
    It is expected that the this function will return true if successfuly, i.e. if the value 
    meets all expectations (it must successfully convert to desired type and be in an 
    acceptable range).

    FLAGS are params with no value. It will automatically check that 'value' is empty and 
    return an error if it isn't.
    
    PRE_PARAM / PRE_FLAG
    These processed before the fsb is populated. The fsb parameter to the function is always
    NULL.
  
    C++ Standard reads in section 7.3.1.1 Unnamed Spaces, paragraph 2:
      “The use of the static keyword is deprecated when declaring objects in a
       namespace scope, the unnamed namespace provides a superior alternative.” 


    Possible improvments: 
          abstract out parameter value validation from parameter implementation using classes 
        such as: IntValidator<min, max>, FloatValidator<min, max>, etc.
*/


void registerCommand(AbstractAction *action, bool prepopulate) //friend of CommandLine
{
    if (prepopulate)
    {
        CommandLine::instance().mPrepopulateCommandActions.push_back(action);
    }
    else
    {
        CommandLine::instance().mCommandActions.push_back(action);
    }
}

#define PARAM_BASE( _ident_, _desc_, _prepopulate_, _hidden_ )      \
	struct Action_##_ident_ : public AbstractAction					\
    {                                                               \
        Action_##_ident_()											\
            : AbstractAction( #_ident_, _desc_, _hidden_ )          \
        {                                                           \
            registerCommand(this, _prepopulate_);                   \
        }                                                           \
                                                                    \
        bool execute(SoundBank *fsb, const QString& value) const;   \
    };                                                              \
    namespace /*anonymous*/                                         \
    {                                                               \
        Action_##_ident_ _ident_##instance;                         \
    }                                                               \
    bool Action_##_ident_::execute(SoundBank *fsb, const QString& value) const

#define PARAM( _ident_ , _desc_ )     PARAM_BASE( _ident_ , _desc_ , false, false )
#define PRE_PARAM( _ident_ , _desc_ ) PARAM_BASE( _ident_ , _desc_ , true, false )
#define HIDDEN_PARAM( _ident_  )      PARAM_BASE( _ident_ , "" , false, true )
#define PRE_HIDDEN_PARAM( _ident_  )  PARAM_BASE( _ident_ , "" , true, true )

#define FLAG_BASE( _ident_, _desc_, _prepopulate_,  _hidden_ )      \
    struct Action_##_ident_ : public AbstractAction                 \
    {                                                               \
        Action_##_ident_()                                          \
            : AbstractAction( #_ident_, _desc_, _hidden_ )          \
        {                                                           \
            registerCommand(this, _prepopulate_);                   \
        }                                                           \
                                                                    \
        bool execute(SoundBank *fsb, const QString& value) const    \
        {                                                           \
            if (!value.isEmpty())                                   \
            {                                                       \
                PRINT_ERR("unexpected value '%s'",                  \
                                value.toAscii().constData());       \
                return false;                                       \
            }                                                       \
            return trigger(fsb);                                    \
        }                                                           \
        inline bool trigger(SoundBank *fsb) const;                  \
    };                                                              \
    namespace /*anonymous*/                                         \
    {                                                               \
        Action_##_ident_ _ident_##instance;                         \
    }                                                               \
    bool Action_##_ident_::trigger(SoundBank *fsb) const


#define FLAG( _ident_ , _desc_ )     FLAG_BASE( _ident_ , _desc_ , false, false )
#define PRE_FLAG( _ident_ , _desc_ ) FLAG_BASE( _ident_ , _desc_ , true, false )
#define HIDDEN_FLAG( _ident_  )      FLAG_BASE( _ident_ , "", false, true )
#define PRE_HIDDEN_FLAG( _ident_  )  FLAG_BASE( _ident_ , "", true, true )


#define ALIAS( _cmd_, _ident_ )                                     \
    struct Empty_##_ident_                                          \
    {                                                               \
        Empty_##_ident_()                                           \
        {                                                           \
            _cmd_##instance.mCommands.push_back(#_ident_);          \
        }                                                           \
    };                                                              \
    namespace /*anonymous*/                                         \
    {                                                               \
        Empty_##_ident_ _ident_##instance;                          \
    }
    


/*
    Old flags/params
*/
PARAM( format, "<format> Target format (default = pcm)\n                     Available formats :\n                     pcm|pcmbigendian|adpcm|celt|mp2|mp3|vag|hevag|gcadpcm|xma|at9|xwma|vorbis" )
{
    bool success;
    FSBANK_FORMAT format = stringToFormat(value, &success);
    if (!success)
    {
        PRINT_ERR("Unknown format %s", value.toAscii().constData());
        return false;
    }

    if (fsb->profile().format() != FSBANK_FORMAT_PCM)
    {
        PRINT_ERR("Couldn't set format %s because format has already been changed to %s", value.toAscii().constData(), formatToString(fsb->profile().format()));
        return false;
    }
    
    PRINT_INFO("Format: %s", formatToString(format));
    fsb->profile().setFormat(format);
    return true;
}
ALIAS( format, f );


PRE_PARAM( build_mode, "s|i|m Build mode\n                     s = Single FSB (default)\n                     i = Single Interleaved FSB\n                     m = Multiple FSBs" )
{
    //hard coded into parse args
    if (!value.compare("i", Qt::CaseSensitive))
    {
        PRINT_INFO("Interleaved");           
        CommandLine::instance().setInterleaved(true);
        return true;
    }
    else if (!value.compare("s", Qt::CaseSensitive))
    {
        PRINT_INFO("Single");
        CommandLine::instance().setInterleaved(false);
        return true;
    }
    else if (!value.compare("m", Qt::CaseSensitive))
    {
        PRINT_INFO("Mutiple");
        CommandLine::instance().setMultipleBanks(true);
        return true;
    }
    else
    {
        return false;
    }
}    
ALIAS( build_mode, m );


PARAM( quality, "0...100 Compression quality (XMA/xWMA/MP2/MP3/AT9/Vorbis) (default = 75)" )
{
    int quality;
    if (convertToInt(value, 0, 100, &quality))
    {
        PRINT_INFO("Quality: %d", quality);
        fsb->profile().setQuality(quality);
        return true;
    }
    return false;
}
ALIAS( quality, q );


PARAM( encryption_key, "[encryptionkey] Encryption key" )
{
    fsb->setEncryptionKey(value);
    PRINT_INFO("Encryption key set to: %s", value.toAscii().constData() );
    return true;
}
ALIAS( encryption_key, e );


FLAG( no_hf_filter, "XMA disable high frequency filtering (Xbox360 only)" )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_FILTERHIGHFREQ, false);
    PRINT_INFO("XMA high frequency filtering disabled");
    return true;
}
ALIAS( no_hf_filter, x )


FLAG( no_seek, "XMA disable seeking to save memory (Xbox360 only)" )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_DISABLESEEKING, true);
    PRINT_INFO("XMA seeking disabled");
    return true;
}
ALIAS( no_seek, s )


FLAG( basic_headers, "Use smaller subsound headers" )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_FSB4_USEBASICHEADERS, true); 
    PRINT_INFO("Using basic headers");
    return true;
}
ALIAS( basic_headers, b );


PRE_FLAG( ignore_errors, "Ignore errors in compilation such as \"file not found\"" )
{
    BuildSystem::instance().setIgnoreErrors(true);
    CommandLine::instance().setIgnoreErrors(true);
    PRINT_INFO("Ignoring errors");
    return true;
}
ALIAS( ignore_errors, i );


FLAG( no_loop, "Disable the automatic behaviour, which is to encode the file as if it was looping." )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_DONTLOOP, true);
    PRINT_INFO("Looping disabled");
    return true;
}
ALIAS( no_loop, l );


FLAG( no_interleaving, "For stereo and above VAG/GCADPCM, don't interleave the data as LRLR.. instead use LLRR type encoding." )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_DONTINTERLEAVE, true);
    PRINT_INFO("Non-interleaved mode");
    return true;
}
ALIAS( no_interleaving, t );


FLAG( generate_c_header, "Generate a C header code file containing subsound names and indices." )
{
    BuildSystem::instance().setCreateIncludeHeader(true);
    PRINT_INFO("C Header generation enabled");
    return true;
}
ALIAS( generate_c_header, n );


/*
    New flags/params
*/
PARAM( profile, "Override settings with a specific profile" )
{
    if ( !Workspace::instance().loadProfile(&fsb->profile(), value) )
    {
        //error
        return false;
    }
    PRINT_INFO( "Using profile: %s", value.toAscii().constData() );
    return true;
}

PARAM( thread_count, "Number of threads to use for concurrent subsound encoding" )
{
    int threadCount = 0;
    if ( !convertToInt(value, 1, 32, &threadCount) )
    {
        return false;
    }
    System::instance().setThreadCount( threadCount );
    PRINT_INFO( "Thread count: %d", threadCount );
    return true;
}

PRE_PARAM( cache_dir, "Use specified directory for cache files" )
{
    QDir dir(value);
    if ( value.isEmpty() )
    {
        return false;
    }

    QString absPath = dir.absolutePath();

    if ( !dir.exists() )
    {
        QString dirName = dir.dirName();

        if ( !dir.cdUp() || !dir.exists() || !dir.mkdir(dirName) )
        {
            PRINT_ERR("Unable to create cache directory: %s", absPath.toAscii().constData());
            return false;
        }
    }

    System::instance().setCacheDir( absPath );
    PRINT_INFO( "Using cache directory: %s", absPath.toAscii().constData() );
    return true;
}

PRE_PARAM( verbosity , "0...5 Verbosity of logging" )
{
    int verbosity;
    if (convertToInt(value, 0, Logger::OUTPUTPRIORITY_SILENT, &verbosity))
    {
        if (verbosity > 5)
        {
            PRINT_CRIT("* * * debug verbosity * * *");
        }
        Logger::OUTPUTPRIORITY priority = (Logger::OUTPUTPRIORITY)(Logger::OUTPUTPRIORITY_SILENT - verbosity);
        Logger::instance().setPrintVerbosity(priority);
        return true;
    }
    return false;
}

PRE_FLAG( allow_fsb, "Allow FSBs to be used as source files" )
{
    SoundFileValidator::instance().allowFSB(true);
    PRINT_INFO( "Allowing FSB source files" );
    return true;
}

PRE_FLAG( help , "Display command line help" )
{
    CommandLine::instance().printHelp();
    Logger::instance().ungag();

    //help displayed, now just quit
    exit(0);
    return true;
}

PRE_FLAG( recursive, "Recursively scan subdirectories for files" )
{
    CommandLine::instance().setRecursive(true);
    PRINT_INFO( "Recursive directory scan enabled" );
    return true;
}

FLAG( optimize_samplerate, "Optimize sample rate (default = off)" )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_OPTIMIZESAMPLERATE, true);
    PRINT_INFO( "Samplerate optimization enabled" );
    return true;
}

FLAG( write_proj, "Write out a project file instead of building a soundbank file" )
{
    CommandLine::instance().setWriteProjectFile(true);
    PRINT_INFO( "Writing out project instead of FSB" );
    return true;
}

FLAG( rebuild, "Don't load cache files, re-encode everything from scratch" )
{
    BuildSystem::instance().setDontLoadCacheFiles(true);    
    PRINT_INFO( "Rebuild enabled" );
    return true;
}

FLAG( no_guid, "Disable GUID generation in FSB header." )
{
    fsb->profile().setBuildFlag(FSBANK_BUILD_NOGUID, true);
    PRINT_INFO("GUID generation disabled");
    return true;
}
ALIAS( no_guid, g );


/*
    Deprecated flags/params
*/
PRE_HIDDEN_PARAM( O )
{
    PRINT_ERR("O is deprecated, use 'optimize_samplerate' instead");
    return false;
}

PRE_HIDDEN_PARAM( r )
{
    PRINT_ERR("r is deprecated");
    return false; 
}

PRE_HIDDEN_FLAG( d )
{
    PRINT_ERR("d is deprecated");
    return false;
}

PRE_HIDDEN_FLAG( h )
{
    PRINT_WARN("h is deprecated");
    return true; //non-fatal
}

HIDDEN_PARAM( p )
{
    PRINT_WARN("p is deprecated, use 'pcmbigendian' in place of 'pcm' for PS3 and Xbox360");

    if (!value.compare("ps3", Qt::CaseInsensitive) ||
        !value.compare("xbox360", Qt::CaseInsensitive) )
    {
        if (fsb->profile().format() != FSBANK_FORMAT_PCM)
        {
            return false;
        }

        fsb->profile().setFormat(FSBANK_FORMAT_PCM_BIGENDIAN);
    }
    return true; //non-fatal
}

PRE_HIDDEN_FLAG( z )
{
    Logger::instance().println(Logger::OUTPUTPRIORITY_SILENT, "z is deprecated, use '-verbosity 0' instead");
    Logger::instance().setPrintVerbosity(Logger::OUTPUTPRIORITY_SILENT);
    return true; //non-fatal
}




/*
    CommandLine
*/
CommandLine::CommandLine() : mInterleaved(false), 
                             mWriteProjectFile(false),
                             mMultipleBanks(false)
{ }


void CommandLine::printHelp()
{
// print at highest priority (silent) because it has been specifically requested
#define WRITE(msg) Logger::instance().write(Logger::OUTPUTPRIORITY_SILENT, msg)

    char msg[128];
    sprintf(msg, "\n%s version %x.%02x.%02x (%s)\nCopyright (c) Firelight Technologies Pty, Ltd. 2011\n\n", APP_NAME, APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_REVISION, __DATE__);
    WRITE(msg);
    WRITE("Command line switches :\n\n");

    const int INDENTATION_AMOUNT = 20;
    foreach (AbstractAction *action, mPrepopulateCommandActions)
    {
        if (action != NULL && !action->mHidden)
        {
            WRITE("-");
            WRITE( action->mCommands[0].toAscii().constData() );

            for (int i = action->mCommands[0].length(); i < INDENTATION_AMOUNT; ++i)
            {
                WRITE(" ");
            }
            WRITE( action->mDescription );
            WRITE("\n");
        }
    }
    
    foreach (AbstractAction *action, mCommandActions)
    {
        if (action != NULL && !action->mHidden)
        {
            WRITE("-");
            WRITE( action->mCommands[0].toAscii().constData() );

            for (int i = action->mCommands[0].length(); i < INDENTATION_AMOUNT; ++i)
            {
                WRITE(" ");
            }
            WRITE( action->mDescription );
            WRITE("\n");
        }
    }

    WRITE("\n");
    WRITE("Examples :\n\n");
    WRITE("fsbankexcl -o MyBank.fsb <source>\n");
    WRITE("\n");
    WRITE("Note: A .fsproj or .lst file can be used as the source.\n");
#undef WRITE
}

bool CommandLine::isPath(const char *str)
{    
    /*
        Note: this is unsafe, it *REQUIRES* a null terminator, it should only be used on string literals
    */
    //search for slashes or dots
    for(const char *c = (str + 1); *c != '\0'; ++c)
    {
        if (*c == '\\' || *c == '/' || *c == '.')
        {
            return true;
        }
    }
    return false;
}


bool CommandLine::init()
{    
#if !defined(_DEBUG) || 0
    //gag the logger until we know what the desired verbosity is
    Logger::instance().gag();
#endif
    //set default to disallow fsb as source files on cmd line
    SoundFileValidator::instance().allowFSB(false);

    return true;
}


bool CommandLine::parseArgs(int argc, char *argv[], QStringList *source, QString *dest, CommandLine::ArgList *args)
{
    const char *const EMPTY = ""; //this is a valid pointer to a null string literal
    bool success = true;

    Arg current;
    current.name = EMPTY;
    current.value = EMPTY;

    //start at 1 because argv[0] is the name of the program's .exe
    bool sourceFound = false;
    for (int i = 1; i < argc; ++i) 
    {
        if ( isPath(argv[i]) )
        {
            if (current.name[0] == 'o') //destination
            {
                if (!dest->isEmpty())
                {
                    PRINT_ERR("Destination specified twice");
                    success = false;
                }
                *dest = argv[i];
                //-o is special case so don't store it!
                current.name = EMPTY;
                continue;
            }
            else if (QString("cache_dir").compare(current.name, Qt::CaseInsensitive) == 0)
            {
                // ignore
            }
            else if (!sourceFound)     //source
            {
                /*
                    Expand to full path before adding
                */
                QFileInfo f(argv[i]);
                QString s = f.absoluteFilePath();
                source->push_back(s);
                sourceFound = true;
                continue;
            }
        }

        if (argv[i][0] == '-' || argv[i][0] == '/')
        {
            if (current.name != EMPTY)
            {
                args->push_back(current);
                current.value = EMPTY;
            }
#if 0 //redundant code?
            if (current.value != EMPTY)
            {
                //value with no name
                PRINT_ERR("Unkown command '%s'", argv[i]);
                success = false;
            }
#endif
            current.name = (char*)&argv[i][1]; //remove the '-' or '/'
        }
        else
        {
            // not a path and not a flag
            if (current.name == EMPTY)
            {
                PRINT_ERR("Couldn't parse '%s', is it missing a '-'?", argv[i]);
                success = false;
            }
            else if (current.value != EMPTY)
            {
                PRINT_ERR("detected two consecutive args without a '-' ('%s' and '%s')", argv[i-1], argv[i]);
                success = false;
            }
            else
            {
                current.value = argv[i];
            }
        }
    }

    if (current.name != EMPTY)
    {
        args->push_back(current);
    }    

    PRINT_DEBUG("\nsource:");
    foreach(QString s, *source)
    {
        PRINT_DEBUG( "  %s", s.toAscii().constData() );
    }
    PRINT_DEBUG( "destination:\n  %s", dest->toAscii().constData() );
    PRINT_DEBUG( "args:" );
    foreach(Arg a, *args)
    {
        PRINT_DEBUG("  %s %s", a.name, a.value);
    }
    PRINT_DEBUG("\n");

    return success;
}


bool CommandLine::processPrepopulateArgs(ArgList *args)
{
    //soundbank hasn't been populated so pass in NULL
    SoundBank *fsb = NULL;

    bool success = true;
    for (ArgList::iterator itr = args->begin();
         itr != args->end();)
    {
        Arg& arg = *itr;
        AbstractAction *action = mPrepopulateCommandActions.find(arg.name);
        if (action != NULL)
        {
            PRINT_DEBUG("processing: -%s %s", arg.name, arg.value);
            if (!action->execute(fsb, arg.value))
            {
                //command returned false
                PRINT_ERR("Unable to process arg '-%s' with value '%s'", arg.name, arg.value);
                
                if (!action->mHidden)
                {
                    PRINT_INFO( "%s - %s", action->mCommands[0].toAscii().constData(), action->mDescription );
                }

                success = false;
            }
            //remove arg
            itr = args->erase(itr);
        }
        else
        {
            ++itr;
        }
    }
    return success;
}

bool CommandLine::validateArgs(const QStringList& source, const QString& dest, const ArgList& args)
{
    bool isValid = true;

    //TODO: more validation

    if (source.isEmpty())
    {
        PRINT_ERR("source not specified");
        isValid = false;
    }
    if (dest.isEmpty() && !mMultipleBanks)
    {
        PRINT_ERR("destination not specified");
        isValid = false;
    }

    return isValid;
}


bool CommandLine::populateFSB(const QStringList& path, SoundBank **fsb)
{
    PRINT_INFO("\nGathering files...");
    QStringList sourceFileList;
    if (!getFileListFromPath(path, &sourceFileList)) { return false; }

    if (path.count() == 1)
    {
        //attempt to load as a project file (suppress any errors)
        Logger::OUTPUTPRIORITY realPriority = Logger::instance().printVerbosity();
        Logger::instance().setPrintVerbosity(Logger::OUTPUTPRIORITY_SILENT);
        *fsb = Workspace::instance().loadSoundBank(path.first());
        Logger::instance().setPrintVerbosity(realPriority);

        if (*fsb != NULL)
        {
            PRINT_MSG("Successfully loaded project %s", path.first().toAscii().constData() );
            return true;
        }
    }

    *fsb = Workspace::instance().createSoundBank();

    PRINT_INFO("\nAnalysing files...");
    if (mInterleaved)
    {
        Subsound *subsound = (*fsb)->newEmptySubsound();
        foreach(QString filePath, sourceFileList)
        {
            if (!subsound->addFile(filePath))
            {
                PRINT_INFO("skipped: '%s' not a valid sound file", filePath.toAscii().constData());
            }
        }

        return (subsound->count() != 0);
    }
    else
    {
        foreach(QString filePath, sourceFileList)
        {
            if ( !(*fsb)->addSubsound(filePath) )
            {
                PRINT_INFO("skipped: '%s' not a valid sound file", filePath.toAscii().constData());
            }
        }
        
        return ( !(*fsb)->isEmpty() );
    }
}


bool CommandLine::getFileListFromPath(const QStringList& pathList, QStringList *sourceFileList, const QString cwd)
{
    static int indentation = 0;
    ++indentation;

    foreach (QString path, pathList)
    {   
        QString fullPath;
        if ( !cwd.isEmpty() ) 
        {
            //prepend current working directory to the path
            fullPath = cwd + '/' + path;
        }
        else
        {
            fullPath = path;
        }

        QDir dir(fullPath);

        //path is directory
        if (dir.exists())
        {
            PRINT_DEBUG("%s[%s]", WHITESPACE(indentation * 2), path.toAscii().constData());

            //add files in directory to list
            QStringList newFiles = dir.entryList(QStringList(), QDir::Files);
            foreach(QString file, newFiles) { PRINT_DEBUG("%s%s", WHITESPACE(indentation * 2 + 2), file.toAscii().constData()); } //debug

            //prepend all strings with the path before adding to the list
            for(QStringList::iterator itr = newFiles.begin(); itr != newFiles.end(); ++itr)
            {
                itr->prepend(fullPath + '/');
            }

            *sourceFileList += newFiles;

            if (mRecursive)
            {
                //recursively find all the files in subdirectories
                QStringList subDirs = dir.entryList(QStringList(), QDir::NoDotAndDotDot | QDir::Dirs);
                getFileListFromPath(subDirs, sourceFileList, fullPath);
            }
            continue;
        }
        //path is file
        else if(dir.exists(path))
        {
            PRINT_DEBUG("%s%s", WHITESPACE(indentation * 2), path.toAscii().constData());
            sourceFileList->push_back(path);
            continue;
        }

        //neither a file or directory        
        PRINT_ERR("Couldn't locate '%s'", fullPath.toAscii().constData() );
        if ( dir.isRelative() )
        {
            PRINT_INFO("[relative to '%s']", QDir::current().path().toAscii().constData() );
        }
        --indentation;
        Q_ASSERT(false);
        return false;
    }

    --indentation;
    return true;
}


bool CommandLine::processArgs(const ArgList& args, SoundBank *fsb)
{
    PRINT_INFO("\nProcessing args...");
    if (fsb == NULL) { return false; }

    bool success = true;
    foreach(Arg arg, args)
    {
        AbstractAction *action = mCommandActions.find(arg.name);
        if (action != NULL)
        {
            PRINT_DEBUG("processing: -%s %s", arg.name, arg.value);
            if (!action->execute(fsb, arg.value))
            {
                //command returned false
                PRINT_ERR("Unable to process arg '-%s' with value '%s'", arg.name, arg.value);
                
                foreach( QString cmd, action->mCommands )
                {
                    PRINT_INFO( "%s ", cmd.toAscii().constData() );
                }
                PRINT_INFO( action->mDescription );

                success = false;
            }
        }
        else
        {
            // command not found
            PRINT_ERR("Unknown arg '-%s'", arg.name);
            success = false;
        }
    }
    return success;
}


bool CommandLine::buildBank(int argc, char *argv[])
{
    if (!init())
    {
        PRINT_MSG("An error occurred during initilization");
        Logger::instance().ungag();
        return false;
    }

    ArgList args;    
    QString destPath;
    QStringList sourcePath;
    if (!parseArgs(argc, argv, &sourcePath, &destPath, &args))
    {
        PRINT_MSG("An error occurred while parsing args");
        Logger::instance().ungag();
        return false;
    }

    if (!processPrepopulateArgs(&args) && !mIgnoreErrors)
    {
        PRINT_MSG("An error occurred while processing args");
        Logger::instance().ungag();
        return false;
    }

    if (!validateArgs(sourcePath, destPath, args) && !mIgnoreErrors)
    {
        PRINT_MSG("An error occured while validating input");
        PRINT_INFO("\ntype -help for a full list of options");
        Logger::instance().ungag();
        return false;
    }

    SoundBank *fsb = NULL;
    if (!populateFSB(sourcePath, &fsb) && !mIgnoreErrors)
    {
        PRINT_MSG("An error occurred while populating soundbank");
        Logger::instance().ungag();
        return false;
    }

    if (!processArgs(args, fsb) && !mIgnoreErrors)
    {
        PRINT_MSG("An error occurred while processing args");
        Logger::instance().ungag();
        return false;
    }

    //unagag after processing args so that the appropriate verbosity is used
    Logger::instance().ungag();

    if (fsb && fsb->fileName().isEmpty() && !mMultipleBanks)
    {
        //user specified a directory as the path make the name of the bank the name
        //of the first sourcefile in the first subsound
        fsb->setOutputFilePath( destPath 
                                    + 
                                ((destPath.endsWith('/') || destPath.endsWith('\\')) ? QString() : QDir::separator()) 
                                    + 
                                fsb->at(0)->at(0)->fileName() 
                                    +
                                '.'
                                    +
                                SOUNDBANK_FILE_EXTENSION );
    }

    if (mWriteProjectFile)
    {
        QString projectFilePath = destPath;

        if (!projectFilePath.endsWith(QString(".") + PROJECT_FILE_EXTENSION))
        {
            projectFilePath += QString(".") + PROJECT_FILE_EXTENSION;
        }

        PRINT_MSG( "Writing out xml data to %s", projectFilePath.toAscii().constData() );
        Workspace::instance().saveSoundBank(fsb, projectFilePath);
    }
    else if (fsb)
    {
        fsb->setOutputFilePath(destPath);
        PRINT_MSG( "Compiling soundbank %s", destPath.toAscii().constData() );

        if (mMultipleBanks)
        {
            SoundBank *temp = Workspace::instance().createSoundBank();
            QDir dir( fsb->outputFilePath() );
            if ( !dir.exists() )
            {
                QString dirName = dir.dirName();
                if ( !dir.cdUp() || !dir.exists() )
                {
                    PRINT_ERR( "directory not found %s", dir.path().toAscii().constData() );
                    return false;
                }
                dir.mkdir( dirName );
            }
            QString outputPath = dir.absolutePath();

            while ( !fsb->empty() )
            {
                temp->append( fsb->back() );                
                temp->setOutputFilePath( outputPath + "/" + temp->front()->fileName() + ".fsb" );
                temp->profile() = fsb->profile();
                fsb->pop_back();

                BuildSystem::instance().enqueueBuild(temp);

                while (BuildSystem::instance().update())
                {
                    Sleeper::sleep_ms(20);
                }

                temp->clear();
            }
        }
        else
        {
            BuildSystem::instance().enqueueBuild(fsb);

            while (BuildSystem::instance().update())
            {
                Sleeper::sleep_ms(20);
            }
        }
    }

    return true; 
}




} //FSBANK
