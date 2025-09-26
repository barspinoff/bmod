#include "loaded_project_tree_widget.h"

#include <QVBoxLayout>
#include <QItemSelectionModel>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
//#include <QTreeView>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QMessageBox>
#include "collapsible_subsection.h" //only for SearchField
#include <QSettings>


LoadedProjectsTreeWidget::LoadedProjectsTreeWidget(QWidget *parent) : QWidget(parent)
{
    /*
        Create Model
    */
    mLoadedProjectsModel = (ProjectTreeModel *)SoundManager::getSingleton()->getProjectHierarchy();
    mFilteredModel = new TreeFilter();
    mFilteredModel->setSourceModel(mLoadedProjectsModel);
    mFilteredModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    /*
        Create Widget
    */
    QVBoxLayout *layout = new QVBoxLayout();

    // Create Text Entry Box
    mFilterText = new SearchField();
    layout->addWidget(mFilterText);
    
    // Create Project Tree View
    mTreeView = new ProjectTreeView();
    mTreeView->setModel(mFilteredModel);
//PAS    mFilteredModel->setView(mTreeView);
    mTreeView->setHeaderHidden(true);
    mTreeView->setDragEnabled(true);
    mTreeView->setDragDropMode(QAbstractItemView::DragDrop);
    
    layout->addWidget(mTreeView);

    mSelectionModel = mTreeView->selectionModel();
  
    connect(mFilterText,  SIGNAL(textChanged(const QString &)),  this, SLOT(updateFilter()));
    connect(mTreeView,    SIGNAL(doubleClicked(QModelIndex)),    this, SLOT(createSoundEmitter(QModelIndex)));
    connect(mTreeView,    SIGNAL(clicked(QModelIndex)),          this, SLOT(selectEventItem(QModelIndex)));
    
    setLayout(layout);
    
    
    this->setMinimumSize(150,250);
    

    createActions();
}

LoadedProjectsTreeWidget::~LoadedProjectsTreeWidget()
{

}

bool LoadedProjectsTreeWidget::createActions()
{
    actionLoadProject = new QAction("&Load Media...", this);
    //actionLoadProject->setShortcut(tr("Ctrl+L"));
    actionLoadProject->setStatusTip("Load a FMOD Designer FEV");
    connect(actionLoadProject, SIGNAL(triggered()), this, SLOT(loadProject()));

    actionUnloadProject = new QAction("&Unload", this);
    //actionUnloadProject->setShortcut(tr("Ctrl+U"));
    actionUnloadProject->setStatusTip("Unload selected project");
    connect(actionUnloadProject, SIGNAL(triggered()), this, SLOT(unloadProject()));

    return true;
}

void LoadedProjectsTreeWidget::updateMenu()
{
    updateUnloadActionText();
}


void LoadedProjectsTreeWidget::updateFilter()
{
    mFilteredModel->setFilterFixedString( mFilterText->getText() );
}


void LoadedProjectsTreeWidget::loadProject()
{
    QString fileName;

    fileName = QFileDialog::getOpenFileName(this,
       "Load FMOD Designer Project", "/media", "FMOD Designer Project (*.fev)");

    if (!fileName.isEmpty())
    {
        SoundManager::getSingleton()->loadProject(fileName);
    }

    mLoadedProjectsModel = (ProjectTreeModel *)SoundManager::getSingleton()->getProjectHierarchy();
    mFilteredModel->setSourceModel(mLoadedProjectsModel);

    /*
        Set the dirty flag.
    */
    {
        QSettings settings("FMOD", "FMOD Sandbox");
        settings.setValue("dirty", 1);
    }
}


void LoadedProjectsTreeWidget::unloadProject()
{
    QString               projectName;
    QList<SoundEmitter*>  emittersToRemove;
    
    projectName = actionUnloadProject->data().toString();
    SoundManager::getSingleton()->querySoundEmitters(projectName, &emittersToRemove);
        
    if (emittersToRemove.size() == 0)
    {
        SoundManager::getSingleton()->unloadProject(projectName);
    }
    else
    {
        int input = QMessageBox::question(this, 
                           QString("Unload Project '%0'").arg(projectName), 
                           QString("Unloading project '%0' will remove %1 sound emitters,"
                                   " are you sure?").arg(projectName).arg(emittersToRemove.size()),QMessageBox::Ok | QMessageBox::Cancel, QMessageBox::Cancel);

        switch (input) 
        {
            case QMessageBox::Ok:
            {
                SoundManager::getSingleton()->unloadProject(projectName);
                /*
                    Set the dirty flag.
                */
                {
                    QSettings settings("FMOD", "FMOD Sandbox");
                    settings.setValue("dirty", 1);
                }
                break;
            }
            case QMessageBox::Cancel:
            {
                // Do nothing
                break;
            }
        }
    }
}


void LoadedProjectsTreeWidget::contextMenuEvent(QContextMenuEvent *event)
{
    QMenu menu(this);

    menu.addAction(actionLoadProject);
    updateUnloadActionText();
    menu.addAction(actionUnloadProject);

    menu.exec(event->globalPos());
}


bool LoadedProjectsTreeWidget::updateUnloadActionText()
{    
    QStandardItem *currentSelectedItem = mLoadedProjectsModel->itemFromIndex(mFilteredModel->mapToSource(mSelectionModel->currentIndex()));
    
    if (currentSelectedItem)
    {
        QString projectName = getProjectName(currentSelectedItem);
        actionUnloadProject->setEnabled(true);
        actionUnloadProject->setText(QString("&Unload \"%0\"").arg(projectName));
        actionUnloadProject->setData(projectName);
    }
    else
    {
        actionUnloadProject->setEnabled(false);
    }

    return true;
}


void LoadedProjectsTreeWidget::createSoundEmitter(QModelIndex index) // REDUNDANT?
{
    QStandardItem *currentSelectedItem = mLoadedProjectsModel->itemFromIndex(mFilteredModel->mapToSource(index));
    
    if (currentSelectedItem)
    {
        if (!currentSelectedItem->child(0,0)) // Check for no children
        {
            QString eventPath = getEventPath(currentSelectedItem);
            SoundManager::getSingleton()->createSoundEmitter(eventPath);
        }
    }
}


void LoadedProjectsTreeWidget::createSoundEmitter()
{
    // Note: check that there are items selected
    QModelIndex index = mSelectionModel->selectedIndexes().at(0);
    QStandardItem *currentSelectedItem = mLoadedProjectsModel->itemFromIndex(mFilteredModel->mapToSource(index));
    
    if (currentSelectedItem)
    {
        if (!currentSelectedItem->child(0,0)) // Check for no children
        {
            SoundEmitter *newEmitter;

            QString eventPath = getEventPath(currentSelectedItem);
            newEmitter = SoundManager::getSingleton()->createSoundEmitter(eventPath);
            SoundManager::getSingleton()->setSelectedSoundEmitter(newEmitter); //Note: because Game_engine needs to manipulate the new emitter and the only way it can get it is using SoundManager->getSleceted()
        }
    }
}

QString LoadedProjectsTreeWidget::getProjectName(QStandardItem *item)
{
    QString projectName;

    if (!item)
    {
        actionUnloadProject->setEnabled(false);
    }
    else
    {
        QStandardItem *itr;
        itr = item;

        while(itr->parent()) // Find highest parent (project)
        {
           itr = itr->parent();
        }

        projectName = itr->text();
    }

    return projectName;
}


QString LoadedProjectsTreeWidget::getEventPath(QStandardItem *item)
{
    QString eventPath = item->text();

    while(item = item->parent()) //set (item = parent) and check it's not null
    {
        eventPath.prepend("/");
        eventPath.prepend(item->text());
    }

    return eventPath;
}

void LoadedProjectsTreeWidget::selectEventItem(QModelIndex index)
{
    QString         eventPath;
    QStandardItem  *clickedItem = NULL;
    
    clickedItem = mLoadedProjectsModel->itemFromIndex(mFilteredModel->mapToSource(index));
    if (clickedItem && clickedItem->isSelectable())
    {
        eventPath = getEventPath(clickedItem);
    }

    SoundManager::getSingleton()->setSelectedEventPath(eventPath);
}
