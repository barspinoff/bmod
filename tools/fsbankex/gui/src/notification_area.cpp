#include "notification_area.hpp"

#include "logger.hpp"

#include <QTextEdit>
#include <QVBoxLayout>


namespace FSBANK
{



NotificationArea::NotificationArea(QWidget *parent) :
    mTextEdit( new QTextEdit() )
{    

    mTextEdit->setReadOnly(true);
    Logger::instance().setPrintToQTextEdit(mTextEdit);


    /*
        Create Widget
    */
    QVBoxLayout *layout = new QVBoxLayout();    
    layout->addWidget(mTextEdit);    
    setLayout(layout);

}


NotificationArea::~NotificationArea()
{
    // make sure logger doesn't try to print to qtextedit after it's been destroyed!!
    Logger::instance().setPrintToQTextEdit(NULL);
}



} //FSBANK