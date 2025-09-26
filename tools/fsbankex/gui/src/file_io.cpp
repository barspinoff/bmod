#include "file_io.hpp"
#include "workspace.hpp"
#include "utility_functions.hpp"
#include "build_system.hpp"


#include <QFile>
#include <QDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QApplication>
#include <QProgressBar>
#include <QTimer>
#include <QUrl>
#include <QSettings>

namespace FSBANK
{


FileIO::FileIO(QObject *parent) : 
    QObject(parent),
    mProgressBar(new QProgressBar()),
    mBuildTimer(new QTimer(this))
{ 
    mProgressBar->setRange(0, 100);
    mProgressBar->setHidden(true);

    Q_CONNECT(mBuildTimer, SIGNAL(timeout()), this, SLOT(updateBuild()));
}


FileIO::~FileIO()
{
    Q_DISCONNECT(mBuildTimer, SIGNAL(timeout()), this, SLOT(updateBuild()));
    delete mBuildTimer;
}

void FileIO::appendFileExtension(QString *string, const char *extension)
{
    if (!string->endsWith(extension))
    {
        string->append(tr(".") + extension);
    }
}

QString FileIO::projectFileName()
{
#if 0 //todo: just use the file name 
    int start = 0;
    int end = 0;

    start = mCurrentFileName.lastIndexOf('/'); 
    //PAS end = mCurrentFileName.indexOf('.', start);
    end = mCurrentFileName.indexOf('.', 0);
    return mCurrentFileName.mid(start, end - start);
#else
    return mCurrentFileName;
#endif
}


SoundBank* FileIO::projectNew()
{    
    CHECK_BOOL(projectClose());

    SoundBank *bank = Workspace::instance().createSoundBank();    
    bank->setOutputFilePath( System::instance().getBankDir() + '/' + "untitled.fsb");
    mCurrentFileName = QString();
    emit needRefresh();
    return bank;
}

SoundBank* FileIO::projectOpen()
{
    QFileDialog dialog(parent());
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDirectory(System::instance().getBankDir());
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    QString nameFilter;
    nameFilter.sprintf("%s Project (*.%s)", APP_NAME, PROJECT_FILE_EXTENSION );
    dialog.setNameFilter( nameFilter );
    dialog.setViewMode(QFileDialog::Detail);
    CHECK_BOOL(dialog.exec());
        
    QString projectPath = dialog.selectedFiles().at(0);
    if(projectPath.isEmpty())
    {
        projectNew();
        return NULL;
    }

    //check that file exists
    QFile file(projectPath);
    if (!file.open(QFile::ReadOnly | QFile::Text)) 
    {
        PRINT_ERR("Cannot read file %s:\n%s.", projectPath.toAscii().constData(), file.errorString().toAscii().constData() );
        projectNew();
        return NULL;
    }
    file.close();

    SoundBank *bank = projectOpenInternal(projectPath);
    if (bank == NULL)
    {
        bank = projectNew();
    }

    return bank;
}

SoundBank* FileIO::projectOpenInternal(const QString& projectPath)
{
    // Close current project
    CHECK_BOOL( projectClose() );
    
    emit statusMessage(QString("Opening project: %0").arg(projectPath));

    QApplication::setOverrideCursor(Qt::WaitCursor);
    bool success = false;
    Logger::instance().gag();
    SoundBank *bank = Workspace::instance().loadSoundBank(projectPath);
    if (bank != NULL)
    {
        PRINT_INFO("Successfully loaded project %s", projectPath.toAscii().constData());
        emit statusMessage("Project loaded");
		mCurrentFileName = projectPath;
        appendRecentFiles(projectPath);
        emit needRefresh();
        success = true;
        Logger::instance().ungag();
    }
    else
    {
        // Squash all warnings/info
        Logger::OUTPUTPRIORITY oldVerbosity = Logger::instance().printVerbosity();
        Logger::instance().setPrintVerbosity( Logger::OUTPUTPRIORITY_ERROR );
        Logger::instance().ungag();
        Logger::instance().setPrintVerbosity( oldVerbosity );

        PRINT_ERR("Couldn't load file: %s", projectPath.toAscii().constData());
    }
    QApplication::restoreOverrideCursor();
    return bank;
}


SoundBank* FileIO::importListFile()
{
    QString fileName;
    QFileDialog dialog( parent() );
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDirectory(System::instance().getImportDir());
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setNameFilter( tr("List file (*." LISTFILE_FILE_EXTENSION ")") );
    dialog.setViewMode(QFileDialog::Detail);
    CHECK_BOOL( dialog.exec() );
    fileName = dialog.selectedFiles().at(0);
    CHECK_BOOL( !fileName.isEmpty() );
	
	System::instance().setImportDir(fileName);

    //close current project
    projectClose();

	bool success = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    SoundBank *bank = Workspace::instance().loadSoundBank(fileName);
    if (bank != NULL)
    {        
        PRINT_INFO("Successfully imported %s", fileName.toAscii().constData());
		
		// Replace .lst extension with .fsproj
		fileName.chop(3);
		fileName.append(PROJECT_FILE_EXTENSION);
        mCurrentFileName = fileName;

		success = true;
        emit needRefresh();
    }
    else
    {
        PRINT_ERR("Couldn't load file: %s", fileName.toAscii().constData());
        projectNew(); //PAS - create a new project
    }
    QApplication::restoreOverrideCursor();
    
	return bank;
}


bool FileIO::projectSave()
{
    bool overwrite = true;
    return projectSaveInternal(overwrite);
}


bool FileIO::projectSaveAs()
{
    bool overwrite = false;
    return projectSaveInternal(overwrite);
}


bool FileIO::projectClose()
{
    CHECK_BOOL(maybeSave());

    Workspace::instance().unloadSoundBank(Workspace::instance().getFirstBank());
    emit needRefresh();
    return true;
}


bool FileIO::projectSaveInternal(bool overwriteCurrent)
{
    if (Workspace::instance().isEmpty() ||
        Workspace::instance().getFirstBank()->isEmpty() )
    {
        PRINT_INFO("Nothing to save");
        return false;
    }

    QString fileName;
    if (overwriteCurrent && !mCurrentFileName.isEmpty())
    {
        fileName = mCurrentFileName;
    }
    else
    {
        QFileDialog dialog(parent());
        dialog.setFileMode(QFileDialog::AnyFile);
        dialog.setDirectory(System::instance().getBankDir());
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        QString nameFilter;
        nameFilter.sprintf("%s Project (*.%s)", APP_NAME, PROJECT_FILE_EXTENSION );
        dialog.setNameFilter( nameFilter );
        dialog.setViewMode(QFileDialog::Detail);
        CHECK_BOOL(dialog.exec());
        fileName = dialog.selectedFiles().at(0);
        CHECK_BOOL(!fileName.isEmpty());

        appendFileExtension(&fileName, PROJECT_FILE_EXTENSION);
    }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    SoundBank *bank = Workspace::instance().getFirstBank();

    bool success = false;
    if (bank->save(fileName))
    {
        mCurrentFileName = fileName;        
        appendRecentFiles(fileName);//PAS - is this path?
        emit needRefresh();
    }
    QApplication::restoreOverrideCursor();

    return success;
}


bool FileIO::maybeSave()
{
    SoundBank *bank = Workspace::instance().getFirstBank();
    if (!Workspace::instance().isEmpty() && !bank->isEmpty() && bank->isModified()) 
    {
        QMessageBox::StandardButton ret = 
            QMessageBox::warning(parent(), APP_NAME,
                                 tr("The project has been modified.\n Do you want to save your changes?"),
                                 QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

        switch (ret)
        {
        case QMessageBox::Cancel:
            return false;

        case QMessageBox::Save:
            projectSaveInternal(true);
            //fall through
        case QMessageBox::Discard:
            return true;
        }
        Q_ASSERT(false);
    }
    return true;
}


void FileIO::profileSave()
{
    QString fileName;
    QFileDialog dialog( parent() );
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDirectory(System::instance().getProfileDir());
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setNameFilter( tr("SoundProfile (*." PROFILE_FILE_EXTENSION ")") );
    dialog.setViewMode(QFileDialog::Detail);
    if (!dialog.exec()) { return; }
    fileName = dialog.selectedFiles().at(0);
    if (fileName.isEmpty()) { return; }
    appendFileExtension(&fileName, PROFILE_FILE_EXTENSION);
    
    if (!Workspace::instance().saveProfile(Workspace::instance().getFirstBank()->profile(), fileName))
    {        
        PRINT_ERR("Couldn't save profile to %s", fileName);
    }
    emit needRefresh(); //PAS
}

void FileIO::profileLoad()
{
    QString fileName;
    QFileDialog dialog( parent() );
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setDirectory(System::instance().getProfileDir());
    dialog.setAcceptMode(QFileDialog::AcceptOpen);
    dialog.setNameFilter( tr("SoundProfile (*." PROFILE_FILE_EXTENSION ")") );
    dialog.setViewMode(QFileDialog::Detail);
    if (!dialog.exec()) { return; }
    fileName = dialog.selectedFiles().at(0);
    if ( fileName.isEmpty() ) { return; }

    Workspace::instance().loadProfile(&Workspace::instance().getFirstBank()->profile(), fileName);
    
    emit needRefresh();
}


bool FileIO::soundBankBuild()
{
    return soundBankBuildInternal(false);
}


bool FileIO::soundBankRebuild()
{
    return soundBankBuildInternal(true);
}


bool FileIO::soundBankBuildInternal(bool rebuild)
{
    if (Workspace::instance().isEmpty()) 
    {
        PRINT_INFO("Nothing to build: no project loaded");
        return false;
    }

    SoundBank *bank = Workspace::instance().getFirstBank();
    if (bank->isEmpty())
    {
        PRINT_INFO("Nothing to build: project empty");
        return false;
    }

    if (bank->profile().quality() == 0)
    {
        PRINT_INFO("Cannot build: quality is 0");
        return false;
    }

    QDir dir(bank->fileLocation());
    if (!dir.exists())
    {
        QMessageBox::StandardButton ret = 
            QMessageBox::warning(parent(), APP_NAME,
                                 tr("The output directory %0 doesn't exist, would you like it to be created?").arg(bank->fileLocation()),
                                 QMessageBox::Yes | QMessageBox::Cancel );

        switch (ret)
        {
        case QMessageBox::Yes:
            if (!dir.mkpath("."))
            {
                PRINT_ERR("Unable to create path '%s'", bank->fileLocation().toAscii().constData());
                return false;
            }
            break;

        default:
            Q_ASSERT(false);
        case QMessageBox::Discard:
        case QMessageBox::Cancel:
            PRINT_MSG("Build aborted");
            return false;
        }
    }

    mProgressBar->setHidden(false);
    emit statusMessage("Processing subsounds");
    BuildSystem::instance().setDontLoadCacheFiles(rebuild ? true : false);
    BuildSystem::instance().enqueueBuild(bank);
    mBuildTimer->start(BUILD_UPDATE_INTERVAL);
    return true;
}


void FileIO::updateBuild()
{
    if (!BuildSystem::instance().update())
    {
        mBuildTimer->stop();
        mProgressBar->reset();
        mProgressBar->setRange(0, 100);
        mProgressBar->setHidden(true);
        emit statusMessage("Done");
    } 
    else
    {
        float progress = 100.f * BuildSystem::instance().buildProgress();
        if (progress < 0.f)
        {
            //writing fsb: just show busy state
            mProgressBar->setRange(0, 0);
            emit statusMessage("Writing to file");
        }
        else
        {
            mProgressBar->setValue(progress);
        }
    }
}


bool FileIO::soundBankCancelBuild()
{
    BuildSystem::instance().cancelBuild();
    return true;
}

void FileIO::addSourceFiles()
{
    QStringList fileNames = QFileDialog::getOpenFileNames(parent(), "Add source files", System::instance().getSourceDir());
    if (fileNames.isEmpty()) return;

    System::instance().setSourceDir(fileNames[0]);

    QList<QUrl> urls;
    foreach(const QString& s, fileNames) 
    { 
        urls << QUrl::fromLocalFile(s); 
    }

    emit requestAddFiles(urls);
}

void FileIO::appendRecentFiles(const QString& path)
{
    QSettings settings(COMPANY_NAME, APP_NAME);
    QStringList recentFiles;

    int size = settings.beginReadArray("RECENT_PROJECTS");
    for (int i = 0; i < size; ++i)
    {
        settings.setArrayIndex(i);
        recentFiles.append(settings.value("PATH").toString());
    }
    settings.endArray();

    if(!recentFiles.contains(path))
    {
        recentFiles.prepend(path);
    }
    else
    {
        recentFiles.move(recentFiles.indexOf(path), 0);
    }

    settings.beginWriteArray("RECENT_PROJECTS");
    int count = 0;
    foreach(QString path, recentFiles)
    {
        settings.setArrayIndex(count++);
        settings.setValue("PATH", path);
    }
    settings.endArray();
    
    emit recentFilesChanged();
}



} //FSBANK