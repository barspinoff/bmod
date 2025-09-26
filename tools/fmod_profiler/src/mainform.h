#include <QMainWindow>
#include "profilerform.h"

class MainForm : public QMainWindow
{
    Q_OBJECT

  public:
  
    MainForm(QWidget *parent = 0, Qt::WFlags flags = 0);
    ~MainForm();

  private:

    ProfilerForm *mProfilerForm;
};
