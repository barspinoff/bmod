#ifndef MAIN_FORM_H
#define MAIN_FORM_H

#include "game_engine.h"
#include <QMainWindow>
#include "reverb_control.h"
#include "loaded_project_tree_widget.h"
#include "property_sheet_widget.h"
#include "sound_emitter_list_widget.h"
#include "notification_area_widget.h"
#include "file_io.h"
#include "project_properties_dialog.h"
#include "preferences_dialog.h"

#include <QActionGroup>


class MainForm : public QMainWindow
{
    Q_OBJECT

public: 
    MainForm(QWidget *parent = 0, Qt::WFlags flags = 0);
    ~MainForm();

    bool init();
    

private:
   
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createDockWindows();
    void connectMenuActions();
    bool wouldYouLikeToSave(QString title);
    void dirty();
    void clean();
    void closeEvent(QCloseEvent *event);

    void restoreWindowConfig();
    void saveWindowConfig();


/*
    Central Window
*/
//MGB    GameEngineFrame             *mGameEngine;
    GameEngine                  *mGameEngine;

/*
    Dockable Windows
*/
    ReverbControl               *mReverbControl;
    LoadedProjectsTreeWidget    *mLoadedProjectsTree;
    PropertySheetWidget         *mPropertySheet;
    SoundEmitterListWidget      *mSoundEmitterList;
    NotificationAreaWidget      *mNotificationArea;    
    FileIO                      *mFileInterface;

    typedef QList< QDockWidget* > DockWindows;
    DockWindows mDockWindows;

/*
    Dialogs
*/
    ProjectPropertiesDialog   *mProjectProperties;
    PreferencesDialog         *mPreferences;

/* 
    File Menu
*/
    QMenu               *menuFile;
    QAction             *actionNewSandboxProject;
    QAction             *actionOpenSandboxProject;
    QAction             *actionSaveSandboxProject;
    QAction             *actionSaveAsSandboxProject;
    //----------------------------
    // load media
    // unload media
    //----------------------------
    QMenu               *menuRecentMedia;
    QMenu               *menuRecentProjects;
    QAction             *actionQuit;

/* 
    Edit Menu
*/  
    /*
    QMenu               *menuEdit;
    QAction             *actionUndo;
    QAction             *actionRedo;
    */

/* 
    View Menu
*/  
    QMenu               *menuView;
    // Toggle show/hide windows
    // ---------------------------
    QAction             *actionCascadeWindows;

/*
    Options Menu
*/
    QMenu               *menuOptions;
    // ---------------------------
    QMenu               *menuMoveMode;
    QAction                 *actionWalk;
    QAction                 *actionFly;
    QAction                 *actionGhost;
    // ---------------------------
    QMenu               *menuCameraMode;
    QAction                 *actionCameraFPS;
    QAction                 *actionCameraMouseBased;
    // ---------------------------
    QAction             *actionProjectProperties;
    QAction             *actionPreferences;

/*
    Help Menu
*/
    QMenu               *menuHelp;
    QAction             *actionAboutSandbox;

    QActionGroup        *groupMovementModes;
    QActionGroup        *groupCameraModes;
    QAction             *actionLookAtSelectedSoundEmitter;
    QAction             *actionDeleteSelectedSoundEmitter;

private slots:
    void slotNewSandboxProject();
    void slotLoadSandboxProject();
    void slotSaveSandboxProject();
    void slotSaveAsSandboxProject();
    void slotLoadRecentMedia(QAction* action);
    void slotLoadRecentProject(QAction* action);
    void slotAboutSandbox();
    void slotQuit();
    void updateRecentFileMenus();
    void cascadeWindows();

    
signals:
    void loadedProjectChanged();
};


#endif
