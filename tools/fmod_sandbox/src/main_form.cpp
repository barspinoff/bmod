#include "main_form.h"
#include <QMenuBar>
#include <QAction>
#include <QStatusBar>
#include <QDockWidget>
#include <QSettings>
#include <QMessageBox>

// Game Frame
#include <QFrame>
#include <QHBoxLayout>

//#include <QPlainTextArea> // For connecting signals to notificaiton area

MainForm::MainForm(QWidget *parent, Qt::WFlags flags)
    : QMainWindow(parent, flags)
{
    mGameEngine = new GameEngine();

#if 0 
    QFrame *gameFrame = new QFrame();
    QHBoxLayout *hbox = new QHBoxLayout();
    hbox->setContentsMargins(0,0,0,0);
    hbox->addWidget(mGameEngine);
    gameFrame->setLayout(hbox);
    gameFrame->setStyleSheet("QFrame {"
		    "border: 2px solid gray;"
		    "border-radius: 2px; }");
    this->setCentralWidget(gameFrame);
#else
    // Game engine needs to be parented before init to correctly embed Ogre in Qt
    this->setCentralWidget(mGameEngine);
#endif

    mGameEngine->setFocusPolicy(Qt::ClickFocus);
    mGameEngine->setFocus();
}

bool MainForm::init()
{
    createActions();
    createStatusBar();
    createDockWindows();
    createMenus();
    connectMenuActions();
    //createToolBars();

    if (!mGameEngine->init())
    {
        return false;
    }
    
    restoreWindowConfig();
    clean();    
    
    return true;
}

void MainForm::createActions()
{
    /*
        File Menu
    */
    actionNewSandboxProject    = new QAction("&New"    , this); //include icon in constructor    
    actionNewSandboxProject->setShortcut(QKeySequence::New);
    actionOpenSandboxProject   = new QAction("&Open..."   , this); //include icon in constructor
    actionOpenSandboxProject->setShortcut(QKeySequence::Open);
    actionSaveSandboxProject   = new QAction("&Save"      , this); //include icon in constructor
    actionSaveSandboxProject->setShortcut(QKeySequence::Save);
    actionSaveAsSandboxProject = new QAction("Save &As...", this); //include icon in constructor
    actionQuit = new QAction("&Quit", this); //include icon in constructor

    /*
        Edit Menu
    */
    //actionUndo = new QAction("&Undo", this); //include icon in constructor
    //actionRedo = new QAction("&Redo", this); //include icon in constructor
    
    /*
        View Menu
    */
    actionCascadeWindows = new QAction("Cascade", this);

    /*
        Preferences Menu
    */
    actionWalk  = new QAction("Walk",  this);
    actionWalk->setCheckable(true);
    actionFly   = new QAction("Fly",   this);
    actionFly->setCheckable(true);
    actionFly->trigger();
    actionGhost = new QAction("Ghost", this);
    actionGhost->setCheckable(true);
    groupMovementModes = new QActionGroup(this);
    groupMovementModes->addAction(actionWalk);
    groupMovementModes->addAction(actionFly);
    groupMovementModes->addAction(actionGhost);
    actionCameraFPS  = new QAction("First Person Shooter",  this);
    actionCameraFPS->setCheckable(true);
    actionCameraFPS->trigger();
    actionCameraMouseBased  = new QAction("Mouse Based",  this);
    actionCameraMouseBased->setCheckable(true);
    groupCameraModes = new QActionGroup(this);
    groupCameraModes->addAction(actionCameraFPS);
    groupCameraModes->addAction(actionCameraMouseBased);   
    actionProjectProperties = new QAction(ProjectPropertiesDialog::name, this);
    actionPreferences       = new QAction(PreferencesDialog::name, this);

    /*
        Help Menu
    */
    actionAboutSandbox = new QAction("&About", this); //include icon in constructor
}


void MainForm::createMenus()
{
    menuFile = this->menuBar()->addMenu("&File");
    menuFile->addAction(actionNewSandboxProject);
    menuFile->addAction(actionOpenSandboxProject);
    menuFile->addAction(actionSaveSandboxProject);
    menuFile->addAction(actionSaveAsSandboxProject);
    menuFile->addSeparator();    
    menuFile->addAction(mLoadedProjectsTree->actionLoadProject);
    menuFile->addAction(mLoadedProjectsTree->actionUnloadProject);
    menuFile->addSeparator();
    menuRecentMedia = menuFile->addMenu("Recent Media");
    menuRecentProjects = menuFile->addMenu("Recent Projects");
    menuFile->addSeparator();
    menuFile->addAction(actionQuit);

    /*
    menuEdit = this->menuBar()->addMenu("&Edit");
    menuEdit->addAction(actionUndo);
    menuEdit->addAction(actionRedo);
    */

    menuView = this->menuBar()->addMenu("&View");

    for ( DockWindows::Iterator itr = mDockWindows.begin();
          itr != mDockWindows.end(); ++itr)
    {
        menuView->addAction( (*itr)->toggleViewAction() );
    }

    menuView->addSeparator();
    menuView->addAction(actionCascadeWindows);

    this->menuBar()->addSeparator();

    menuOptions = this->menuBar()->addMenu("&Options");
    menuMoveMode = menuOptions->addMenu("Movement Mode");
    menuMoveMode->addAction(actionWalk);
    menuMoveMode->addAction(actionFly);
    menuMoveMode->addAction(actionGhost);
    menuCameraMode = menuOptions->addMenu("Camera Mode");
    menuCameraMode->addAction(actionCameraFPS);
    menuCameraMode->addAction(actionCameraMouseBased);
    menuOptions->addAction(actionProjectProperties);
    menuOptions->addAction(actionPreferences);
    mProjectProperties = new ProjectPropertiesDialog(this);
    mPreferences = new PreferencesDialog(this);

    menuHelp = this->menuBar()->addMenu("&Help");
    menuHelp->addAction(actionAboutSandbox);
}


void MainForm::createToolBars()
{/*
    fileToolBar = addToolBar(tr("File"));
    fileToolBar->addAction(actionNewSandboxProject);
    fileToolBar->addAction(actionSaveSandboxProject);

    editToolBar = addToolBar(tr("Edit"));
    //editToolBar->addAction(undoAct)
*/}

void MainForm::createStatusBar()
{
    // Note, status bar doesn't work as nice as we would like so disable it.
    // We still need it on mac or we lose the ability to resize.
#ifdef Q_WS_MAC
    this->statusBar()->showMessage("Ready");
#else
    this->statusBar()->hide();
#endif
}

void MainForm::createDockWindows()
{
    QDockWidget *dock;

    dock = new QDockWidget("Reverb Control", this);
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    mReverbControl = new ReverbControl(dock);
    mReverbControl->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    mReverbControl->setMinimumSize(80, 80);
    dock->setWidget( mReverbControl );
    addDockWidget(Qt::RightDockWidgetArea, dock);
    mDockWindows.push_back(dock);
    connect(this, SIGNAL(loadedProjectChanged()), mReverbControl, SLOT(slotUpdateAvailableReverbs()) );

    dock = new QDockWidget("Media Browser", this);
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    mLoadedProjectsTree = new LoadedProjectsTreeWidget(dock);
    mLoadedProjectsTree->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    mLoadedProjectsTree->setMinimumSize(200, 200);
    dock->setWidget( mLoadedProjectsTree);
    this->addDockWidget(Qt::LeftDockWidgetArea, dock);
    mDockWindows.push_back(dock);

    dock = new QDockWidget("Property Sheet", this);
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    mPropertySheet = new PropertySheetWidget(dock);
    mPropertySheet->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    mPropertySheet->setMinimumSize(200, 200);
    dock->setWidget(mPropertySheet);
    addDockWidget(Qt::RightDockWidgetArea, dock);
    mDockWindows.push_back(dock);
    
    dock = new QDockWidget("Sound Emitters", this);
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    mSoundEmitterList = new SoundEmitterListWidget(dock);
    mSoundEmitterList->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    mSoundEmitterList->setMinimumSize(200, 200);
    dock->setWidget(mSoundEmitterList);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
    mDockWindows.push_back(dock);
    
    dock = new QDockWidget("Notification Area", this);
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    mNotificationArea = new NotificationAreaWidget(dock);
    mNotificationArea->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    mNotificationArea->setMinimumSize(80, 80);
    dock->setWidget(mNotificationArea);
    addDockWidget(Qt::BottomDockWidgetArea, dock);
    mDockWindows.push_back(dock);

    mFileInterface = new FileIO(this);
}

void MainForm::connectMenuActions()
{
    /*
        Load the Actions (from the loaded projects widget) for the File Menu
    */
    connect(menuRecentMedia, SIGNAL( triggered(QAction*) ), this, SLOT( slotLoadRecentMedia(QAction*) ));
    connect(menuRecentProjects, SIGNAL( triggered(QAction*) ), this, SLOT( slotLoadRecentProject(QAction*) ));
    updateRecentFileMenus();

    //connect(menuProjects, SIGNAL( aboutToShow() ), mLoadedProjectsTree , SLOT( updateMenu() ));
    connect(menuFile, SIGNAL( aboutToShow() ), mLoadedProjectsTree , SLOT( updateMenu() ));

    connect(actionNewSandboxProject,    SIGNAL(triggered()), this, SLOT(slotNewSandboxProject()));
    connect(actionOpenSandboxProject,   SIGNAL(triggered()), this, SLOT(slotLoadSandboxProject()));
    connect(actionSaveSandboxProject,   SIGNAL(triggered()), this, SLOT(slotSaveSandboxProject()));
    connect(actionSaveAsSandboxProject, SIGNAL(triggered()), this, SLOT(slotSaveAsSandboxProject()));
    connect(actionQuit,                 SIGNAL(triggered()), this, SLOT(slotQuit()));
    connect(mSoundEmitterList->actionLookAtSoundEmitter, SIGNAL(triggered()), mGameEngine, SLOT(slotLookAtSelectedSoundEmitter()));
    connect(mSoundEmitterList->actionDeleteSoundEmitter, SIGNAL(triggered()), mGameEngine, SLOT(slotDeleteSelectedSoundEmitter()));
    connect(mGameEngine, SIGNAL(createSoundEmitter()), mLoadedProjectsTree, SLOT( createSoundEmitter()));

    connect(actionCascadeWindows,     SIGNAL(triggered()), this,   SLOT(cascadeWindows()));

    connect(actionWalk,               SIGNAL(triggered()), mGameEngine, SLOT( slotSetMovementWalk()));
    connect(actionFly,                SIGNAL(triggered()), mGameEngine, SLOT( slotSetMovementFly()));
    connect(actionGhost,              SIGNAL(triggered()), mGameEngine, SLOT( slotSetMovementGhost()));
    connect(actionCameraFPS,          SIGNAL(triggered()), mGameEngine, SLOT(slotChangeCameraMode()));
    connect(actionCameraMouseBased,   SIGNAL(triggered()), mGameEngine, SLOT(slotChangeCameraMode()));
    connect(actionCameraMouseBased,   SIGNAL(toggled(bool)), menuMoveMode, SLOT(setDisabled(bool)));
    connect(actionProjectProperties,  SIGNAL(triggered()), mProjectProperties, SLOT(slotShowDialog()));
    connect(actionPreferences,        SIGNAL(triggered()), mPreferences, SLOT(slotShowDialog()));

    connect(mGameEngine,    SIGNAL(changedEmitterPositionOrOrientation()), mPropertySheet, SLOT(slotUpdatePropertySheet()));

    connect(SoundManager::getSingleton(), SIGNAL(recentFilesChanged()), this , SLOT(updateRecentFileMenus()));
    connect(mFileInterface, SIGNAL(recentFilesChanged()), this , SLOT(updateRecentFileMenus()));
    connect(actionAboutSandbox, SIGNAL(triggered()), this, SLOT(slotAboutSandbox()));

}

void MainForm::slotAboutSandbox()
{
    QString message;

    message.sprintf("FMOD Sandbox version %x.%02x.%02x (%s)\n\n", (FMOD_VERSION & 0xFF0000) >> 16, (FMOD_VERSION & 0x00FF00) >> 8, FMOD_VERSION & 0x0000FF, __DATE__);
    message.append("Copyright (c), Firelight Technologies Pty, Ltd. 2008-2011.\n");

    QMessageBox::about(this, "FMOD Sandbox", message);
}                                            

void MainForm::updateRecentFileMenus()
{
    QAction *actionRecentItem = 0;
    QSettings settings("FMOD", "FMOD Sandbox");
    int size;
    QList<QAction*> actionList;

    actionList = menuRecentMedia->actions();
    foreach(QAction *action, actionList)
    {
        delete action;
    }
    actionList = menuRecentProjects->actions();
    foreach(QAction *action, actionList)
    {
        delete action;
    }

    /*
        Read recent files from QSettings
    */
    size = settings.beginReadArray("RECENT_MEDIA");
    if (size == 0)
    {
        menuRecentMedia->setEnabled(false);
    }
    else
    {
        menuRecentMedia->setEnabled(true);
        for (int count = 0; count < size; ++count)
        {
            settings.setArrayIndex(count);
            actionRecentItem = new QAction(settings.value("PATH").toString(), this);
            menuRecentMedia->addAction(actionRecentItem);
        }
    }
    settings.endArray();

    size = settings.beginReadArray("RECENT_PROJECTS");
    if (size == 0)
    {
        menuRecentProjects->setEnabled(false);
    }
    else
    {
        menuRecentProjects->setEnabled(true);
        for (int count = 0; count < size; ++count)
        {
            settings.setArrayIndex(count);
            actionRecentItem = new QAction(settings.value("PATH").toString(), this);
            menuRecentProjects->addAction(actionRecentItem);
        }
    }   
    settings.endArray();
}


MainForm::~MainForm()
{
    // Qt will clean all our UI stuff
}

bool MainForm::wouldYouLikeToSave(QString title)
{
    bool dirty;
    /*
        Get the dirty flag.
    */
    QSettings settings("FMOD", "FMOD Sandbox");
    dirty = settings.value("dirty").toBool();

    if (!dirty)
    {
        return true;
    }
    else
    {
        int input = QMessageBox::question(this, 
                               title, 
                               QString("There have been changes made since the last save."),
                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
                               QMessageBox::Cancel);

        switch (input) 
        {
            case QMessageBox::Save:
            {
                mFileInterface->saveAsSandboxProject();
                return true;
                //break;
            }
            case QMessageBox::Discard:
            {
                return true;
                //break;
            }
            case QMessageBox::Cancel:
            {
                return false;
                //break;
            }
        }
    } 

    return true;
}

void MainForm::slotNewSandboxProject()
{
    if (wouldYouLikeToSave("New Sandbox Project"))
    {
        SoundManager::getSingleton()->unloadAllProjects();
        mPropertySheet->slotUpdatePropertySheet(); // Make sure the param sliders don't try to getValue when there are no projects loaded.
        clean();
        emit loadedProjectChanged();
    }
}

void MainForm::slotLoadSandboxProject()
{
    if (wouldYouLikeToSave("Load Sandbox Project"))
    {
        mFileInterface->loadSandboxProjectDialog();
        clean();
        emit loadedProjectChanged();
    }
}

void MainForm::slotSaveSandboxProject()
{
    if (mFileInterface->saveSandboxProject())
    {
        clean();
        emit loadedProjectChanged();
    }
}

void MainForm::slotSaveAsSandboxProject()
{
    if (mFileInterface->saveAsSandboxProject())
    {
        clean();
        emit loadedProjectChanged();
    }
}

void MainForm::slotLoadRecentMedia(QAction* action)
{
    SoundManager::getSingleton()->loadProject(action->text());
    dirty();
}

void MainForm::slotLoadRecentProject(QAction* action)
{
    if (wouldYouLikeToSave("Load Sandbox Project"))
    {
        if(mFileInterface->loadSandboxProject(action->text()))
        {            
            emit loadedProjectChanged();
        }
        else
        {
            //SoundManager::getSingleton()->unloadAllProjects();
        }
        clean();
    }
}

void MainForm::slotQuit()
{
    this->close();
}

void MainForm::dirty()
{
    /*
        Set the dirty flag.
    */
    static QSettings settings("FMOD", "FMOD Sandbox");
    settings.setValue("dirty", 1);
}

void MainForm::clean()
{
    /*
        Reset the dirty flag.
    */
    static QSettings settings("FMOD", "FMOD Sandbox");
    settings.setValue("dirty", 0);
}


void MainForm::closeEvent(QCloseEvent *event)
{
    if (wouldYouLikeToSave("Quit"))
    {
        saveWindowConfig();
        event->accept();
    }
    else
    {
        event->ignore();
    }
}

void MainForm::restoreWindowConfig()
{
//#ifndef _DEBUG
    // Restore the size/position of all the dock windows.
    QByteArray state;

    if (mFileInterface->restoreMainWindowState(&state))
    {
        QSettings settings("FMOD", "FMOD Sandbox");
        
        this->restoreState(state);

        /*
            Restore the open/floating state of the dock widgets
        */
        {
            int count = 0;
            QList <QWidget*> windowList;
            windowList.append(mLoadedProjectsTree);
            windowList.append(mPropertySheet);
            windowList.append(mSoundEmitterList);
            windowList.append(mNotificationArea);
            windowList.append(mReverbControl);

            foreach(QWidget* window, windowList)
            {
                QDockWidget *dock = ((QDockWidget *)(window->parent()));
                
                settings.beginGroup(QString("window %0").arg(count));
                if (!settings.value("open", true).toBool())
                {
                    dock->close();
                }
                else
                {
                    // Floating
                    if (settings.value("floating", false).toBool())
                    {
                        dock->setFloating(true);
                        dock->resize(settings.value("size").toSize());
                        dock->move(settings.value("position").toPoint());
                    }
                    // Docked
                    else
                    {
                        this->addDockWidget((Qt::DockWidgetArea)settings.value("dock_area").toInt(), dock);
                    }
                }
                settings.endGroup();
                ++count;
            }
        }
    }
//#endif
}

void MainForm::saveWindowConfig()
{    
    if (mFileInterface->saveMainWindowState(this->saveState()))
    {
        QSettings settings("FMOD", "FMOD Sandbox");
        
        /*
            Save the open/floating state of the dock widgets
        */
        {
            int count = 0;
            QList <QWidget*> windowList;
            windowList.append(mLoadedProjectsTree);
            windowList.append(mPropertySheet);
            windowList.append(mSoundEmitterList);
            windowList.append(mNotificationArea);
            windowList.append(mReverbControl);

            foreach(QWidget* window, windowList)
            {
                QDockWidget *dock = ((QDockWidget *)(window->parent()));
                
                settings.beginGroup(QString("window %0").arg(count));
                bool visible = dock->isVisible();
                settings.setValue("open", dock->isVisible());
                settings.setValue("floating", dock->isFloating());
                settings.setValue("dock_area", this->dockWidgetArea(dock));
                settings.setValue("size", dock->size());
                QPoint position = dock->pos(); //PAS
                settings.setValue("position", dock->pos());
                
                settings.endGroup();
                ++count;
            }
        }
    }
}

void MainForm::cascadeWindows()
{
    // Cascade the windows
    QPoint position(this->pos() + QPoint(0, 20));
    QPoint offset(20, 20);

    for ( DockWindows::Iterator itr = mDockWindows.begin();
          itr != mDockWindows.end(); ++itr)
    {
        if ((*itr)->isFloating())
        {
            (*itr)->move( position += offset );
            (*itr)->raise();
        }
    }    
}
