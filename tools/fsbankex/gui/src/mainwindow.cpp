#include "mainwindow.hpp"

#include "project_browser.hpp"
#include "notification_area.hpp"
#include "property_editor.hpp"
#include "workspace.hpp"
#include "utility_functions.hpp"
#include "file_io.hpp"
#include "settings_dialog.hpp"
#include "build_system.hpp"

#include <QtGui>
#include <QFileDialog>


namespace FSBANK
{


MainWindow::MainWindow() :
    mProjectBrowser( new ProjectBrowser( this) ),
    mFileInterface( new FileIO(this) ),
    mSettingsDialog( new SettingsDialog(this) )
{
    setCentralWidget(mProjectBrowser);

    createActions();
    createMenus();
    createToolBars();
    createStatusBar();
    createDockWidgets();

    readSettings();

    setUnifiedTitleAndToolBarOnMac(true);
    
#if 0 //TODO: make this optional

    // Create an empty project
    mFileInterface->projectNew();

#else

    // Load most recent project
    QTimer::singleShot(0, this, SLOT(loadMostRecentProject()));

#endif
}


void MainWindow::closeEvent(QCloseEvent *event)
{
    if (mFileInterface->projectClose()) 
    {
        writeSettings();
        event->accept();
    } 
    else 
    {
        event->ignore();
    }
}


void MainWindow::about()
{
    QString body;
    body.sprintf("%s %x.%02x.%02x %s (%s)\n\nCopyright (c), Firelight Technologies Pty, Ltd. 2004-2011", APP_NAME, APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_REVISION, APP_VERSION_LABEL, __DATE__);

    QMessageBox::about(this, APP_NAME, body);
}


void MainWindow::documentWasModified()
{    
    //setWindowModified(soundbank->isModified());
}


void MainWindow::createActions()
{
    /*
        File Menu
    */
    newAct = new QAction(QIcon(":/icon_new.png"), tr("&New"), this);
    newAct->setShortcuts(QKeySequence::New);
    newAct->setStatusTip(tr("Create a new project"));
    Q_CONNECT(newAct, SIGNAL(triggered()), this, SLOT(projectNew()));

    openAct = new QAction(QIcon(":/icon_open.png"), tr("&Open..."), this);
    openAct->setShortcuts(QKeySequence::Open);
    openAct->setStatusTip(tr("Open an existing project file"));
    Q_CONNECT(openAct, SIGNAL(triggered()), this, SLOT(projectOpen()));

    saveAct = new QAction(QIcon(":/icon_save.png"), tr("&Save"), this);
    saveAct->setShortcuts(QKeySequence::Save);
    saveAct->setStatusTip(tr("Save the project to disk"));
    Q_CONNECT(saveAct, SIGNAL(triggered()), this, SLOT(projectSave()));

    saveAsAct = new QAction(tr("Save &As..."), this);
    //saveAsAct->setShortcuts(QKeySequence::SaveAs);
    saveAsAct->setStatusTip(tr("Save the project under a new name"));
    Q_CONNECT(saveAsAct, SIGNAL(triggered()), this, SLOT(projectSaveAs()));

    importListFileAct = new QAction(tr("&Import from .lst..."), this);
    importListFileAct->setStatusTip(tr("Import from a .lst file"));
    Q_CONNECT(importListFileAct, SIGNAL(triggered()), this, SLOT(importListFile()));
    
    importProfileAct = new QAction(tr("&Import profile..."), this);
    importProfileAct->setStatusTip(tr("Import a profile from disk"));
    Q_CONNECT(importProfileAct, SIGNAL(triggered()), mFileInterface, SLOT(profileLoad()));
    
    exportProfileAct = new QAction(tr("Export profile..."), this);    
    exportProfileAct->setStatusTip(tr("Export the profile to disk"));
    Q_CONNECT(exportProfileAct, SIGNAL(triggered()), mFileInterface, SLOT(profileSave()));

    recentProjectMenu = new QMenu("Recent projects");
    updateRecentFileMenu();

    exitAct = new QAction(tr("E&xit"), this);
    exitAct->setShortcut(tr("Ctrl+Q"));
    exitAct->setStatusTip(tr("Exit the application"));
    Q_CONNECT(exitAct, SIGNAL(triggered()), this, SLOT(close()));


    /*
        Data
    */
    addFilesAct = new QAction(QIcon(":/icon_addfiles.png"), tr("Add audio files..."), this);    
    addFilesAct->setStatusTip(tr("Add new audio source files to soundbank"));
    Q_CONNECT(addFilesAct, SIGNAL(triggered()), mFileInterface, SLOT(addSourceFiles()));


    /*
        Build Menu
    */
    buildAct = new QAction(QIcon(":/icon_build.png"), tr("&Build"), this);
    buildAct->setShortcut(tr("Ctrl+B"));
    buildAct->setStatusTip(tr("Build soundbank (Ctrl+B)"));
    Q_CONNECT(buildAct, SIGNAL(triggered()), mFileInterface, SLOT(soundBankBuild()));
    
    rebuildAct = new QAction(QIcon(":/icon_rebuild.png"), tr("&Rebuild"), this);
    rebuildAct->setShortcut(tr("Ctrl+R"));
    rebuildAct->setStatusTip(tr("Rebuild soundbank (Ctrl+R)"));
    Q_CONNECT(rebuildAct, SIGNAL(triggered()), mFileInterface, SLOT(soundBankRebuild()));

    cancelAct = new QAction(QIcon(":/icon_cancel.png"), tr("C&ancel"), this);
    cancelAct->setShortcut(tr("Ctrl+N"));
    cancelAct->setStatusTip(tr("Cancel Build (Ctrl+N)"));
    Q_CONNECT(cancelAct, SIGNAL(triggered()), mFileInterface, SLOT(soundBankCancelBuild()));

    settingsDialogAct = new QAction(tr("&Settings..."), this);
    settingsDialogAct->setStatusTip(tr("Open the build settings dialog"));
    
    Q_CONNECT(settingsDialogAct, SIGNAL(triggered()), mSettingsDialog, SLOT(exec()));

    /*
        Help Menu
    */
    aboutAct = new QAction(tr("&About"), this);
    aboutAct->setStatusTip(tr("Show the application's About box"));
    Q_CONNECT(aboutAct, SIGNAL(triggered()), this, SLOT(about()));


    /*
        Connect up signals and slots
    */
    Q_CONNECT(mFileInterface, SIGNAL( needRefresh() ), this, SLOT( refresh() ));
    Q_CONNECT(mFileInterface, SIGNAL( statusMessage(const QString&) ), this, SLOT( writeToStatusBar(const QString&) ));
    Q_CONNECT(mFileInterface, SIGNAL( requestAddFiles(const QList<QUrl>&) ), mProjectBrowser, SLOT( addFiles(const QList<QUrl>&) ));
    
    Q_CONNECT(mFileInterface, SIGNAL( recentFilesChanged() ), this, SLOT( updateRecentFileMenu() ));
    Q_CONNECT(recentProjectMenu, SIGNAL( triggered(QAction*) ), this, SLOT( loadRecentProject(QAction*) ));

    Q_CONNECT(&(BuildSystem::instance()), SIGNAL( buildStateChanged() ), this, SLOT( refresh() ));
}

void MainWindow::updateRecentFileMenu()
{
    QList<QAction*> actionList = recentProjectMenu->actions();

    foreach(QAction *action, actionList)
    {
        delete action;
    }
    actionList.clear();

    // Read recent projects from QSettings
    QSettings settings(COMPANY_NAME, APP_NAME);
    int size = settings.beginReadArray("RECENT_PROJECTS");
    if (size == 0)
    {
        recentProjectMenu->setEnabled(false);
    }
    else
    {
        recentProjectMenu->setEnabled(true);
        for (int count = 0; count < size; ++count)
        {
            settings.setArrayIndex(count);
            QAction *action = new QAction(settings.value("PATH").toString(), this);
            recentProjectMenu->addAction(action);
        }
    }
    settings.endArray();
}

void MainWindow::loadRecentProject(QAction *action)
{
    mFileInterface->projectOpenInternal( action->text() );
}

void MainWindow::loadMostRecentProject()
{
    if (recentProjectMenu->actions().count() != 0)
    {
        QString mostRecentProject = recentProjectMenu->actions().at(0)->text();
        
        PRINT_MSG("Loading most recent project: %s", mostRecentProject.toAscii().constData());
        SoundBank *bank = mFileInterface->projectOpenInternal(mostRecentProject);

        if (bank != NULL)
        {
            mProjectBrowser->expandItem( bank );
        }
        else
        {
            recentProjectMenu->actions().removeAt(0);
            mFileInterface->projectNew();
        }
    }
    else
    {
        mFileInterface->projectNew();
    }
}

void MainWindow::createMenus()
{
    fileMenu = menuBar()->addMenu(tr("&File"));
    fileMenu->addAction(newAct);
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(addFilesAct);
    fileMenu->addSeparator();
    fileMenu->addAction(importListFileAct);
    fileMenu->addSeparator();
    fileMenu->addAction(importProfileAct);
    fileMenu->addAction(exportProfileAct);
    fileMenu->addSeparator();
    fileMenu->addMenu(recentProjectMenu);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    buildMenu = menuBar()->addMenu(tr("&Build"));
    buildMenu->addAction(buildAct);
    buildMenu->addAction(rebuildAct);
    buildMenu->addAction(cancelAct);
    buildMenu->addSeparator();
    buildMenu->addAction(settingsDialogAct);

    menuBar()->addSeparator();

    helpMenu = menuBar()->addMenu(tr("&Help"));
    helpMenu->addAction(aboutAct);
}


void MainWindow::createToolBars()
{
    fileToolBar = addToolBar(tr("File"));
    fileToolBar->addAction(newAct);
    fileToolBar->addAction(openAct);
    fileToolBar->addAction(saveAct);

    mediaToolBar = addToolBar(tr("Media"));
    mediaToolBar->addAction(addFilesAct);

    buildToolBar = addToolBar(tr("Build"));
    buildToolBar->addAction(buildAct);
    buildToolBar->addAction(rebuildAct);
    buildToolBar->addAction(cancelAct);    
}


void MainWindow::createStatusBar()
{
    statusBar()->showMessage(tr("Ready"));    
    statusBar()->addPermanentWidget(mFileInterface->buildProgressBar());
}


void MainWindow::createDockWidgets()
{
    QDockWidget *dock = NULL;

    // Set the bottom right corner to contain the property editor
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    
    dock = new QDockWidget("Sound Bank Properties", this); 
#if FLOATING_PROPERTY_EDITOR
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
#else
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
#endif
    mPropertyEditor = new PropertyEditor(dock);
    mPropertyEditor->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    dock->setWidget( mPropertyEditor );
    addDockWidget(Qt::RightDockWidgetArea, dock);

    dock = new QDockWidget("Notification Area", this);
#if FLOATING_NOTIFICATION_AREA
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
#else
    dock->setAllowedAreas(Qt::AllDockWidgetAreas);
    dock->setFeatures(QDockWidget::NoDockWidgetFeatures);
#endif
    mNotificationArea = new NotificationArea(dock);
    //mNotificationArea->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    dock->setWidget( mNotificationArea );
    addDockWidget(Qt::BottomDockWidgetArea, dock);
}


void MainWindow::readSettings()
{
    QSettings settings(COMPANY_NAME, APP_NAME);
    QPoint pos = settings.value("pos", QPoint(200, 200)).toPoint();
    QSize size = settings.value("size", QSize(400, 400)).toSize();
    resize(size);
    move(pos); 
}


void MainWindow::writeSettings()
{
    QSettings settings(COMPANY_NAME, APP_NAME);
    settings.setValue("pos", pos());
    settings.setValue("size", size());
}



void MainWindow::refresh()
{
    setWindowModified(false);
    QString title;
    title.sprintf("%s %x.%02x.%02x", APP_NAME, APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_REVISION);
    setWindowTitle( tr("%1[*] - %2")
        .arg( mFileInterface->projectFileName() )
        .arg( title ));
    
    bool empty = Workspace::instance().isEmpty();

    mPropertyEditor->setEnabled(!empty);    
    mPropertyEditor->setCurrentSoundBank(Workspace::instance().getFirstBank()); 

    mProjectBrowser->update();
    
    bool isBuilding = BuildSystem::instance().isBuilding();
    buildAct->setEnabled(!empty && !isBuilding);
    rebuildAct->setEnabled(!empty && !isBuilding);
    cancelAct->setEnabled(!empty && isBuilding);

    importProfileAct->setEnabled(!empty);
    exportProfileAct->setEnabled(!empty);
#if 0
    QWidget::update(); //force repaint
#endif
}

void MainWindow::writeToStatusBar(const QString& message)
{
    statusBar()->showMessage(message, 1500);
}

bool MainWindow::projectNew()
{
    SoundBank *bank = mFileInterface->projectNew();
    if ( bank == NULL )
    {
        return false;
    }

    mProjectBrowser->expandItem( bank );
    return true;
}

bool MainWindow::projectOpen()
{
    SoundBank *bank = mFileInterface->projectOpen();
    if ( bank == NULL )
    {
        return false;
    }

    mProjectBrowser->expandItem( bank );
    return true;
}

bool MainWindow::importListFile()
{
    SoundBank *bank = mFileInterface->importListFile();
    if ( bank == NULL )
    {
        return false;
    }

    mProjectBrowser->expandItem( bank );
    return true;
}

bool MainWindow::projectSave()
{
    return mFileInterface->projectSave();
}

bool MainWindow::projectSaveAs()
{
    return mFileInterface->projectSaveAs();
}

bool MainWindow::projectClose()
{
    return mFileInterface->projectClose();
}

} //FSBANK