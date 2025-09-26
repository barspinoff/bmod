#ifndef COMMAND_LINE_HPP
#define COMMAND_LINE_HPP

#include "workspace.hpp"
#include "utility_classes.hpp"
#include "utility_functions.hpp"

#include <QString>
#include <QDir>


namespace FSBANK
{

struct AbstractAction
{
    AbstractAction(const char *cmd, const char *description, bool hidden) 
        : mDescription(description), mHidden(hidden)
    { mCommands.push_back(cmd); }

    QStringList mCommands;
    const char *mDescription;
    bool mHidden;
    virtual bool execute(SoundBank *fsb, const QString& value) const PURE;
};



class CommandLine : public Singleton<CommandLine>
{
    friend void registerCommand(AbstractAction *action, bool prepopulate);

public:
    CommandLine();
    
    struct Arg
    {
        const char *name;
        const char *value;
    };
    typedef QList<Arg> ArgList;


    bool buildBank(int argc, char *argv[]);    
    void printHelp();
    void setInterleaved(bool interleaved) { mInterleaved = interleaved; }
    void setMultipleBanks(bool multiple) { mMultipleBanks = multiple; }
    void setWriteProjectFile(bool writeProjectFile) { mWriteProjectFile = writeProjectFile; }
    void setRecursive(bool recursive) { mRecursive = recursive; }
    void setIgnoreErrors(bool ignoreErrors) { mIgnoreErrors = ignoreErrors; }

private:
    bool isPath(const char *str);

    bool init();
    bool parseArgs(int argc, char *argv[], QStringList *source, QString *dest, ArgList *args);
    bool processPrepopulateArgs(ArgList *args);
    bool validateArgs(const QStringList& source, const QString& dest, const ArgList& args);
    bool populateFSB(const QStringList& path, SoundBank **fsb);
    bool processArgs(const ArgList& args, SoundBank *fsb);
    bool getFileListFromPath(const QStringList& pathList, QStringList *sourceFileList, const QString cwd = QString());

    class CommandActions : public QList<AbstractAction*>
    {
    public:
        AbstractAction* find(QString cmd)
        {
            //allow double dash and remove the second one
            if ( cmd.startsWith('-') )
            {
                cmd = cmd.right(cmd.length() - 1);
            }

            for(iterator itr = begin(); itr != end(); ++itr)
            {
                foreach(QString c, (*itr)->mCommands)
                {
                    if (!c.compare(cmd, Qt::CaseInsensitive)) { return *itr; }
                }
            }
            return NULL;
        }
    };

    CommandActions mPrepopulateCommandActions;
    CommandActions mCommandActions;

    SoundProfile mProfile;
    bool         mInterleaved;
    bool         mMultipleBanks;
    bool         mWriteProjectFile;
    bool         mRecursive;
    bool         mIgnoreErrors;
};



} //namespace FSBANK

#endif //COMMAND_LINE_HPP