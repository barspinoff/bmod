#ifndef LOADED_PROJECT_TREE_WIDGET_H
#define LOADED_PROJECT_TREE_WIDGET_H

#include "sound_manager.h"
#include "tree_filter.h"
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFrame>
#include <QMimeData>
#include <QTreeView>
#include <QUrl>
#include <QWidget>

class ProjectTreeView;
class ProjectTreeModel;

class QLineEdit;
class SearchField;
class QMenu;
class QAction;
class QItemSelectionModel;
class QStandardItemModel;
class QStandardItem;


class LoadedProjectsTreeWidget : public QWidget
{
    Q_OBJECT
private slots:
    void updateFilter();
    void loadProject();
    void unloadProject();
    void selectEventItem(QModelIndex index);

public slots:
    void updateMenu();
    void createSoundEmitter(QModelIndex index);
    void createSoundEmitter();

public:
    LoadedProjectsTreeWidget(QWidget *parent = 0);
    ~LoadedProjectsTreeWidget();
    bool        updateUnloadActionText();
    bool        dirty;

    QAction                 *actionLoadProject;
    QAction                 *actionUnloadProject;

private:
    void contextMenuEvent(QContextMenuEvent *event);
    bool createActions();
    QString getEventPath(QStandardItem *item);
    QString getProjectName(QStandardItem *item);

    //QStandardItemModel      *mLoadedProjectsModel;
    ProjectTreeModel        *mLoadedProjectsModel;
    TreeFilter              *mFilteredModel;

    //QTreeView               *mTreeView;
    ProjectTreeView             *mTreeView;
    SearchField             *mFilterText;
    QItemSelectionModel     *mSelectionModel;
};

class ProjectTreeView : public QTreeView
{
  public:
    
    ProjectTreeView(QWidget *parent = 0) : QTreeView(parent)
    {
    
    }

  private:

    void dragEnterEvent(QDragEnterEvent *evt)
    {
        if (evt->mimeData()->hasUrls())
        {
            evt->acceptProposedAction();
        }
    }
    
    void dragMoveEvent(QDragMoveEvent *evt)
    {
        
    }

    void dropEvent(QDropEvent *evt)
    {
        const QMimeData* data = evt->mimeData();
        
        if (data->hasUrls())
        {
            foreach(QUrl url, data->urls())
            {
                SoundManager::getSingleton()->loadProject(url.toLocalFile());
            }
        }
    }
    
    void dragLeaveEvent(QDragLeaveEvent *evt)
    {
        
    }
};

#endif
