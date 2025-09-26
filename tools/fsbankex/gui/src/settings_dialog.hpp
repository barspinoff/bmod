#ifndef SETTINGS_DIALOG_HPP
#define SETTINGS_DIALOG_HPP

#include "utility_widgets.hpp"
#include "utility_functions.hpp"
#include "utility_classes.hpp"
#include "build_system.hpp"

#include <QDialog>
#include <QLabel>
#include <QVBoxLayout>
#include <QPushButton>
#include <QCheckBox>


namespace FSBANK
{
    class SettingsDialog : public QDialog
    {
        Q_OBJECT

    public:
        SettingsDialog(QWidget *parent = NULL) : QDialog(parent)
        {
            QVBoxLayout* layout = new QVBoxLayout();
            layout->addStretch(1);

            mOutputDir = new EnhancedDirectoryLineEdit(this);
            layout->addWidget(new QLabel("Default output directory"));
            layout->addWidget(mOutputDir);

            mCacheDir = new EnhancedDirectoryLineEdit(this);
            layout->addWidget(new QLabel("Cache Directory"));
            layout->addWidget(mCacheDir);

            mProfileDir = new EnhancedDirectoryLineEdit(this);
            layout->addWidget(new QLabel("Profile Directory"));
            layout->addWidget(mProfileDir);

            mThreadCountSlider = new EnhancedSlider(1, 32, 4, 31, 0);
            layout->addWidget(new QLabel("Thread count"));
            layout->addWidget(mThreadCountSlider);

            mGenerateCodeHeader = new QCheckBox("Generate C Header", this);
            layout->addWidget(mGenerateCodeHeader);

            updateText();

            layout->addStretch(2);
            // Buttons
            {
                QHBoxLayout *buttonLayout = new QHBoxLayout();
                buttonLayout->addStretch();

                QPushButton *okButton = new QPushButton("OK");
                Q_CONNECT(okButton, SIGNAL(clicked()), this, SLOT(accept()));
                buttonLayout->addWidget(okButton);

                QPushButton *cancelButton = new QPushButton("Cancel");
                Q_CONNECT(cancelButton, SIGNAL(clicked()), this, SLOT(reject()));
                buttonLayout->addWidget(cancelButton);

                layout->addLayout(buttonLayout);
            }

            QWidget::setLayout(layout);
            QWidget::setMinimumSize(500, 190);
            QWidget::setWindowTitle("Build Settings");
            QDialog::setSizeGripEnabled(false);
            
            Q_CONNECT(this, SIGNAL(accepted()), this, SLOT(updateDirectories()));
            Q_CONNECT(this, SIGNAL(rejected()), this, SLOT(updateText()));
        }

    private slots:
        void updateDirectories()
        {
            System::instance().setBankDir( mOutputDir->path() );
            System::instance().setCacheDir( mCacheDir->path() );
            System::instance().setProfileDir( mProfileDir->path() );
            BuildSystem::instance().setThreadCount( mThreadCountSlider->getValue() );
            BuildSystem::instance().setGenerateCodeHeader( mGenerateCodeHeader->isChecked() );
            System::instance().finalizeSettings();
            updateText();
        }

        void updateText()
        {
            mOutputDir->setPath(System::instance().getBankDir(), false);
            mCacheDir->setPath(System::instance().getCacheDir(), false);
            mProfileDir->setPath(System::instance().getProfileDir(), false);
            mThreadCountSlider->setValue( BuildSystem::instance().threadCount() );
            mGenerateCodeHeader->setChecked( BuildSystem::instance().generateCodeHeader() );
        }

    private:
        EnhancedDirectoryLineEdit *mOutputDir;
        EnhancedDirectoryLineEdit *mCacheDir;
        EnhancedDirectoryLineEdit *mProfileDir;
        EnhancedSlider            *mThreadCountSlider;
        QCheckBox                 *mGenerateCodeHeader;
    };


} //FSBANK






#endif //SETTINGS_DIALOG_HPP