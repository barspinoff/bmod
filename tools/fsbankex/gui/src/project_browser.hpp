#ifndef PROJECT_BROWSER_HPP
#define PROJECT_BROWSER_HPP


#include <QWidget>
#include <QTreeView>
#include <QSortFilterProxyModel>

#include "settings.hpp"

//hacks
#define VIEW_EXPANSION_HACK 1 //currently the project view doesn't behave properly without this hack
#define DROP_INDICATOR_HACK 1 //currently this is the only way to make Qt draw a line between list items

namespace FSBANK
{
#if ENABLE_SEARCH_FIELD
    class SearchField;
#endif
    class ProjectTreeView;
    class WorkspaceModel;
    class ProxyTreeModel;

    class AbstractItem;
    

    /*
        Project Browser Dock Widget
    */
    class ProjectBrowser : public QWidget
    {
        Q_OBJECT
    public:
        ProjectBrowser(QWidget *parent = NULL);

        QAction *removeAct;
        QAction *interleaveAct;
        void contextMenuEvent(QContextMenuEvent *event);

        void update();
        void expandItem(AbstractItem *item);

    public slots:
        void removeItems();
        void interleaveSubsounds();

        void addFiles(const QList<QUrl>& urls);

#if VIEW_EXPANSION_HACK
        void saveViewState();
        void restoreViewState();

    private:
        void saveItemExpansionState(AbstractItem *item);
        void restoreItemExpansionState(AbstractItem *item);
#endif
    private:

#if ENABLE_SEARCH_FIELD
        SearchField     *mSearchField;
#endif
        ProjectTreeView *mTreeView;        
        WorkspaceModel  *mWorkspaceModel;
        ProxyTreeModel  *mProxyTreeModel;

#if VIEW_EXPANSION_HACK
        struct 
        {
            int horizontalScroll;
            int verticalScroll;
            QList<AbstractItem*> expandedItems;
        } mViewState;
#endif
    };


    /*
        Project Browser Tree View
    */    
    class ProjectTreeView : public QTreeView
    {
        Q_OBJECT

    public:        
        ProjectTreeView(QWidget *parent = NULL);
    
    signals:
        void filesDropped(const QList<QUrl>& urls);
        void itemsDropped(AbstractItem *dropSite, QList<AbstractItem*> draggedItems);

    private:
        void dragEnterEvent(QDragEnterEvent *evt);  
        void dropEvent(QDropEvent *evt);
        
#if DROP_INDICATOR_HACK
        bool viewportEvent(QEvent *event);

        void hideDropIndicator();
        void showDropIndicator(int y);

        struct 
        {
            QWidget *line;
            bool dragging;
            QPoint lastPress;
            QModelIndex currentIndex;
        } mDropIndicator;
#endif
    };


    /*
        Project Browser Tree Filter Proxy Model.

          This class duplicates the data in the model feeds sorted/filted
        data to the view.
    */
    class ProxyTreeModel : public QSortFilterProxyModel
    {
        Q_OBJECT
        
    public:
        ProxyTreeModel(QObject *parent = NULL) : QSortFilterProxyModel(parent) {}

        QStringList mimeTypes() const;
        QMimeData *mimeData(const QModelIndexList &indexes) const;
        Qt::ItemFlags ProxyTreeModel::flags(const QModelIndex &index) const;
    protected:
         bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
         bool checkChildren(QModelIndex currentIndex) const;
    };


} //FSBANK


#endif //PROJECT_BROWSER_HPP