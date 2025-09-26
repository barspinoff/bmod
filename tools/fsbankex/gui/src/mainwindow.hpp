#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP


#include <QMainWindow>
#include "settings.hpp"



class QAction;
class QMenu;
class QPlainTextEdit;

namespace FSBANK
{
    class ProjectBrowser;
    class NotificationArea;
    class PropertyEditor;
    class SoundBank;
    class FileIO;
    class SettingsDialog;
 
    class MainWindow : public QMainWindow
    {
        Q_OBJECT

    public:
        MainWindow();

    protected:
        void closeEvent(QCloseEvent *event);

    private slots:
        void about();
        void documentWasModified();

        void refresh();        
        void updateRecentFileMenu();
        void loadRecentProject(QAction *action);
        void loadMostRecentProject();
        void writeToStatusBar(const QString& message);

        bool projectNew();
        bool projectOpen();
        bool projectSave();
        bool projectSaveAs();
        bool projectClose();

		bool importListFile();

    private:
        void createActions();
        void createMenus();
        void createToolBars();
        void createStatusBar();
        void createDockWidgets();
        void readSettings();
        void writeSettings();
        bool maybeSave();


        // Widgets
        ProjectBrowser   *mProjectBrowser;
        NotificationArea *mNotificationArea;
        PropertyEditor   *mPropertyEditor;
        FileIO           *mFileInterface;

        //Dialog
        SettingsDialog   *mSettingsDialog;


        QMenu *fileMenu;
        QMenu *buildMenu;
        QMenu *helpMenu;
        QToolBar *fileToolBar;
        QToolBar *buildToolBar;
        QToolBar *mediaToolBar;


        //file operations
        QAction *newAct;
        QAction *openAct;
        QAction *saveAct;
        QAction *saveAsAct;
        //---------------
        QAction *importListFileAct;
        //---------------
        QAction *importProfileAct;
        QAction *exportProfileAct;
        //---------------        
        QMenu   *recentProjectMenu;
        //---------------
        QAction *exitAct;

        //data operations
        QAction *addFilesAct;

        //build operations
        QAction *buildAct;
        QAction *rebuildAct;
        QAction *cancelAct;
        //---------------
        QAction *settingsDialogAct;


        QAction *aboutAct;
    };

} //FSBANK 
 
#endif

