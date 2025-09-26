#ifndef NOTIFICATION_AREA_HPP
#define NOTIFICATION_AREA_HPP

#include <QWidget>

class QTextEdit;

namespace FSBANK
{
    class NotificationArea : public QWidget
    {
    public:
        NotificationArea(QWidget *parent = 0);
        ~NotificationArea();

    private:
        QTextEdit *mTextEdit;
    };

}



#endif NOTIFICATION_AREA_HPP