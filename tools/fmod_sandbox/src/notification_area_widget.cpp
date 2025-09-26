#include "notification_area_widget.h"

NotificationAreaWidget::NotificationAreaWidget(QWidget *parent) : QTextEdit(parent)
{
    connect(LogManager::getSingleton(), SIGNAL(logNotification(QString, LogType)), this, SLOT(logNotification(QString, LogType)));
    
    this->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

void NotificationAreaWidget::logNotification(QString message, LogType type)
{
    switch (type)
    {
        case Log_Error:
        {
            this->setTextColor(Qt::darkRed);
            break;
        }
        case Log_Warning:
        {
            this->setTextColor(Qt::darkYellow);
            break;
        }
        case Log_Debug:
        {
            this->setTextColor(Qt::darkBlue);
            break;
        }
        case Log_Normal_High:
        {
            this->setTextColor(Qt::black);
            break;
        }
        case Log_Normal_Medium:
        {
            this->setTextColor(Qt::black);
            break;
        }
        case Log_Normal_Low:
        {
            this->setTextColor(Qt::black);
            break;
        }
    }

    this->append(message); 
}
