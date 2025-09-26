#ifndef FILE_IO
#define FILE_IO


#include "utility_classes.hpp"

#include <QObject>
#include <QString>


class QProgressBar;
class QTimer;
class QUrl;

namespace FSBANK
{
    class SoundBank;

    class FileIO : public QObject
    {
        Q_OBJECT

    public:
        FileIO(QObject *parent);
        ~FileIO();        

        QString projectFileName();
        QProgressBar* buildProgressBar() { return mProgressBar; }

        SoundBank* projectNew();
        SoundBank* projectOpen();
		SoundBank* importListFile();
        SoundBank* projectOpenInternal(const QString& projectPath);

        bool projectSave();
        bool projectSaveAs();
        bool projectClose();

    public slots:
        void profileLoad();
        void profileSave();

        bool soundBankBuild();
        bool soundBankRebuild();
        bool soundBankCancelBuild();

        void addSourceFiles();

    private slots:
        void updateBuild();

    signals:
        void needRefresh();
        void statusMessage(const QString& message);
        void requestAddFiles(const QList<QUrl>& urls);
        void recentFilesChanged();

    private:
        static const int BUILD_UPDATE_INTERVAL = 10;

        bool maybeSave();

        QWidget* parent() { return reinterpret_cast<QWidget*>( QObject::parent() ); }

        bool projectCloseInternal();
        bool projectSaveInternal(bool overwriteCurrent);
        bool soundBankBuildInternal(bool rebuild);
        void appendFileExtension(QString *string, const char *extension);
        void appendRecentFiles(const QString& path);

        QString mCurrentFileName;
        QTimer *mBuildTimer;
        QProgressBar *mProgressBar;
};


} //FSBANK



#endif //FILE_IO