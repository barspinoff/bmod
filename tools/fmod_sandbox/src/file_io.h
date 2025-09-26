#ifndef FILE_IO_H
#define FILE_IO_H

#include <QString>
#include <QObject>
#include <QByteArray>

class FileIO : public QObject
{
    Q_OBJECT

public:
    FileIO(QObject *parent = 0);
    ~FileIO();

    void loadSandboxProjectDialog();
    bool loadSandboxProject(QString fileName);
    bool saveSandboxProject();
    bool saveAsSandboxProject();

    bool saveMainWindowState(const QByteArray& state);
    bool restoreMainWindowState(QByteArray *state) const;



private:
    
    QString     mCurrentFileName;

    bool        save();
    bool        getSaveFilePath(QString *path);
    bool        appendRecentFiles(const QString& path);

signals:
    void    recentFilesChanged();

};







#endif