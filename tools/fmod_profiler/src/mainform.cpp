#include "mainform.h"

MainForm::MainForm(QWidget *parent, Qt::WFlags flags)
    : QMainWindow(parent, flags)
{
    mProfilerForm = new ProfilerForm();
    
    this->setCentralWidget(mProfilerForm);
}

MainForm::~MainForm()
{
    // Qt will clean all our UI stuff
}
