#ifndef SOUND_MANAGER_INCLUDED
#define SOUND_MANAGER_INCLUDED

#include "sound_emitter.h"
#include "fmod_event.hpp"
#include "fmod_event_net.hpp"
#include <QHash>
#include <QMimeData>
#include <QObject>
#include <QStandardItemModel>
#include <QString>

class ProjectTreeModel : public QStandardItemModel
{
  private:

    QString     mimeTypes (const QModelIndexList &indexes) const;
    QMimeData*  mimeData  (const QModelIndexList &indexes) const;
};

class SoundManager : public QObject
{
    Q_OBJECT

  public:

    SoundManager();
    ~SoundManager();

    static SoundManager*      getSingleton             ();
    bool                      init                     ();
    bool                      update                   (float elapsedTime, Ogre::Vector3 position, Ogre::Vector3 forward, Ogre::Vector3 up);

    bool                      loadProject              (QString projectFilePath);
    bool                      unloadProject            (QString projectName);
    bool                      unloadAllProjects        ();
    QString                   getSelectedEventPath     ();
    void                      setSelectedEventPath     (QString eventPath);

    QList<QString>            getOutputModeNames       (); //This cant return a reference because it creates a temporary
    QList<QString>&           getDriverNames           (const QString& outputModeName = NULL);
    unsigned int              getDSPBufferSize         ();
    QString                   getCurrentOutputModeName ();
    int                       getCurrentDriverIndex    ();
    void                      setStartUpSettings       (const QString& outputName, int driverIndex, unsigned int bufferSize);

    bool                      stopAll                  ();
    SoundEmitter*             createSoundEmitter       (QString eventPath);
    bool                      deleteSoundEmitter       (SoundEmitter *soundEmitter);
    bool                      setSoundEmitterName      (SoundEmitter *soundEmitter, QString newName);
    SoundEmitter*             getSelectedSoundEmitter  ();
    void                      setSelectedSoundEmitter  (SoundEmitter *soundEmitter);
    SoundEmitter*             getSoundEmitterByName    (QString name);
      
    QList< QString >          getReverbPresets         ();
    bool                      setSystemReverb          (const QString& presetName);
    bool                      setSystemReverbInternal  ();
    QString&                  getSystemReverb          ();
    bool                      setSystemReverbEnabled   (bool enabled);
    bool                      getSystemReverbEnabled   ();

    ProjectTreeModel*         getProjectHierarchy      ();
    QStandardItemModel*       getSoundEmitterList      ();
    QHash<QString, QString>*  getProjectNameToPathMap  ();
    bool                      querySoundEmitters       (QString projectName, QList<SoundEmitter*> *foundEmitters);

    bool                      set3DSoundProperties     (float dopplerScale, float distanceFactor, float rolloffScale);
    bool                      get3DSoundProperties     (float *dopplerScale, float *distanceFactor, float *rolloffScale);

  private:

    static SoundManager            *mSingletonInstance;
    bool                            mInitialised;
    FMOD::EventSystem              *mEventSystem;
    FMOD::System                   *mSystem;
    QString                         mSelectedEventPath;
    QList<QString>                  mDriverNames;

    SoundEmitter*                   mSelectedSoundEmitter;
    ProjectTreeModel                mProjectHierarchy;
    QStandardItemModel              mSoundEmitterList;
    QHash<QString, QString>         mProjectNameToPathMap;
    QHash<QString, SoundEmitter*>   mEmitterNameToObjectMap;

    QString                         mSystemReverbName;
    bool                            mSystemReverbEnabled;

    bool recursePopulateProjectHierarchy  (FMOD::EventGroup *pGroup, QStandardItem *pGroupItem);
    bool appendRecentFiles                (const QString &path);


    QMap<int, QString> OUTPUT_MODE;

  signals:

    void recentFilesChanged  ();
    void selectionChanged    ();
    void eventSystemUpdated  (); //PAS
};

#endif
