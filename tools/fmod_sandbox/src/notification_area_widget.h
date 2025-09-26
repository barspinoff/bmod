#ifndef NOTIFICATION_AREA_WIDGET_H
#define NOTIFICATION_AREA_WIDGET_H

#include "log_manager.h"
#include <QTextEdit>

class NotificationAreaWidget : public QTextEdit
{
    Q_OBJECT

  public:

    NotificationAreaWidget(QWidget *parent = NULL);
    
  public slots:
  
    void logNotification(QString message, LogType type);
};

#endif
