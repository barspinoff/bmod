#include "project_browser.hpp"

#include "workspace_model.hpp"
#include "utility_widgets.hpp"

#include <QVBoxLayout>
#include <QDragEnterEvent>
#include <QUrl>
#include <QAction>
#include <QMenu>
#include <QProgressDialog>

#if VIEW_EXPANSION_HACK
# include <QScrollBar>
#endif

#if DROP_INDICATOR_HACK
# include <QTreeWidgetItem>
# include <QHeaderView>
# include <QApplication>
#endif


namespace FSBANK
{

/*********************************
          ProjectBrowser
**********************************/
ProjectBrowser::ProjectBrowser(QWidget *parent) :
#if ENABLE_SEARCH_FIELD
    mSearchField( new SearchField() ),
#endif
    mTreeView( new ProjectTreeView() ),
    mWorkspaceModel( new WorkspaceModel() ),
    mProxyTreeModel( new ProxyTreeModel() )
{
    /*
        Create Widget
    */
    QVBoxLayout *layout = new QVBoxLayout();
    
#if ENABLE_SEARCH_FIELD
    //search field
    layout->addWidget(mSearchField);
#endif

    //proxy model
    mProxyTreeModel->setSourceModel(mWorkspaceModel);
    mProxyTreeModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    //tree view
    mTreeView->setModel(mProxyTreeModel);
    mTreeView->setSortingEnabled(false);
    mTreeView->setHeaderHidden(false);
    mTreeView->setUniformRowHeights(true);
    mTreeView->setAutoExpandDelay(350);
    mTreeView->setSelectionMode(QAbstractItemView::ExtendedSelection);

#if DROP_INDICATOR_HACK
    mTreeView->setDragDropMode(QAbstractItemView::InternalMove);
    mTreeView->setDropIndicatorShown(false);
    mTreeView->setAcceptDrops(true);
#endif

    layout->addWidget(mTreeView);
    setLayout(layout);
    
    interleaveAct = new QAction(tr("&Interleave"), this);
    interleaveAct->setShortcut(tr("Ctrl+I"));
    interleaveAct->setStatusTip(tr("Merge into an interleaved subsound"));
    Q_CONNECT(interleaveAct, SIGNAL(triggered()), this, SLOT(interleaveSubsounds()));
    QWidget::addAction(interleaveAct);

    removeAct = new QAction(tr("&Remove"), this);
    removeAct->setShortcut(Qt::Key_Delete);
    removeAct->setStatusTip(tr("Remove item from project"));
    Q_CONNECT(removeAct, SIGNAL(triggered()), this, SLOT(removeItems()));
    QWidget::addAction(removeAct);


#if VIEW_EXPANSION_HACK
    Q_CONNECT(mWorkspaceModel, SIGNAL(modelAboutToBeReset()), this, SLOT(saveViewState()));
    Q_CONNECT(mWorkspaceModel, SIGNAL(modelReset()),          this, SLOT(restoreViewState()));
#endif

    Q_CONNECT( mTreeView, SIGNAL(filesDropped(const QList<QUrl>&)), this, SLOT(addFiles(const QList<QUrl>&)) );
    Q_CONNECT( mTreeView, SIGNAL(itemsDropped(AbstractItem*, QList<AbstractItem*>)), mWorkspaceModel, SLOT(moveItems(AbstractItem*, QList<AbstractItem*>)) );

    QWidget::setMinimumWidth(300);
}


void ProjectBrowser::update()
{
    mWorkspaceModel->reset();
}


void ProjectBrowser::addFiles(const QList<QUrl>& urls)
{
    if (Workspace::instance().isEmpty()) { return; }

    bool modified = false;
    SoundBank *bank = Workspace::instance().getFirstBank();

    QProgressDialog prog("Analysing files", "&Cancel", 0, urls.count(), this);
    prog.setWindowModality(Qt::WindowModal);

    foreach(QUrl url, urls)
    {
        QString path = url.toLocalFile();
        modified |= (bank->addSubsound(path) != NULL);

        if (prog.wasCanceled()) break;
        prog.setValue(prog.value() + 1);
    }
    
    expandItem(bank);

    if (modified) { update(); }
}


#if VIEW_EXPANSION_HACK ////////////////////////////////////

void ProjectBrowser::saveViewState()
{
    mViewState.horizontalScroll = mTreeView->horizontalScrollBar()->value();
    mViewState.verticalScroll = mTreeView->verticalScrollBar()->value();

    if ( mViewState.expandedItems.isEmpty() )
    {
        int max = Workspace::instance().count();
        for (int i = 0; i < max; ++i)
        {
            SoundBank *bank = Workspace::instance().at(i);
            saveItemExpansionState(bank);
        }
    }
}


void ProjectBrowser::saveItemExpansionState(AbstractItem *item)
{
    //determine if this item is expanded
    QModelIndex modelIndex = mWorkspaceModel->createIndex(item);
    QModelIndex proxyIndex = mProxyTreeModel->mapFromSource(modelIndex);
    if ( mTreeView->isExpanded(proxyIndex) )
    {
        mViewState.expandedItems.push_back(item);
    }

    //process all children items
    int max = item->childCount();
    for (int i = 0; i < max; ++i)
    {
        saveItemExpansionState(item->child(i));
    }
}


void ProjectBrowser::restoreViewState()
{
    if ( !mViewState.expandedItems.isEmpty() )
    {
        int max = Workspace::instance().count();
        for (int i = 0; i < max; ++i)
        {
            SoundBank *bank = Workspace::instance().at(i);
            restoreItemExpansionState(bank);
        }
    }
    mViewState.expandedItems.clear();
    mTreeView->horizontalScrollBar()->setSliderPosition(mViewState.horizontalScroll);
    mTreeView->verticalScrollBar()->setSliderPosition(mViewState.verticalScroll);
}


void ProjectBrowser::restoreItemExpansionState(AbstractItem *item)
{
    //determine if this item was expanded
    if ( mViewState.expandedItems.contains(item) )
    {
        expandItem(item);
    }

    //process all children items
    int max = item->childCount();
    for (int i = 0; i < max; ++i)
    {
        restoreItemExpansionState(item->child(i));
    }
}

#endif // VIEW_EXPANSION_HACK /////////////////////////////////

void ProjectBrowser::expandItem(AbstractItem *item)
{    
    QModelIndex modelIndex = mWorkspaceModel->createIndex(item);
    QModelIndex proxyIndex = mProxyTreeModel->mapFromSource(modelIndex);
    mTreeView->expand(proxyIndex);
}

void ProjectBrowser::contextMenuEvent(QContextMenuEvent *event)
{    
    bool removable = true;
    bool interleavable = true;
    QModelIndexList indices = mTreeView->selectionModel()->selectedIndexes();
    if (indices.count() == 0) { return; }

    foreach(QModelIndex index, indices)
    {
        QModelIndex realIndex = mProxyTreeModel->mapToSource(index);
        AbstractItem *item = static_cast<AbstractItem*>(realIndex.internalPointer());

        RTTI_TYPE type = item->type();
        switch (type)
        {
        case RTTI_WORKSPACE:
        case RTTI_SOUNDBANK:
            removable = false;
        case RTTI_SOURCEFILE:
            interleavable = false;
        case RTTI_SUBSOUND:
            break;
        default:
            //catch corrupt data
            Q_ASSERT(false);
        }
    }

    int numSelected = indices.count()/COLUMNDATA_MAX;
    if (numSelected < 2)
    {
        interleavable = false;
    }

    // create context menu
    QMenu menu(this);
    menu.addAction(removeAct);
    removeAct->setEnabled(removable);
    menu.addAction(interleaveAct);
    interleaveAct->setEnabled(interleavable);

    menu.exec(event->globalPos());
}


void ProjectBrowser::interleaveSubsounds()
{
    QModelIndexList indices = mTreeView->selectionModel()->selectedIndexes();
    QList<Subsound*> items;
    foreach(QModelIndex index, indices)
    {
        QModelIndex realIndex = mProxyTreeModel->mapToSource(index);
        AbstractItem *item = static_cast<AbstractItem*>(realIndex.internalPointer());
        if (item != NULL)
        {
            if (item->type() != RTTI_SUBSOUND)
            {
                PRINT_ERR("can only interleave single subsounds");
                return;
            }
            Subsound *subsound = static_cast<Subsound*>(item);
            if (!items.contains(subsound)) //don't allow duplicates!
            {
                items.push_back(subsound);
            }
        }
    }

    if (items.count() < 2)
    {
        PRINT_ERR("Not enough sounds selected.");
        return;
    }
    
    Subsound *interleavedSubsound = mWorkspaceModel->interleaveSubsounds(items);
#if AUTO_EXPAND_INTERLEAVED
    QModelIndex modelIndex = mWorkspaceModel->createIndex(interleavedSubsound);
    QModelIndex proxyIndex = mProxyTreeModel->mapFromSource(modelIndex);
    mTreeView->expand(proxyIndex);
    update(); //PAS - is update() needed?
#endif
}


void ProjectBrowser::removeItems()
{
    QModelIndexList indices = mTreeView->selectionModel()->selectedIndexes();
    QList<AbstractItem*> items;
    foreach(QModelIndex index, indices)
    {
        QModelIndex realIndex = mProxyTreeModel->mapToSource(index);
        AbstractItem *item = static_cast<AbstractItem*>(realIndex.internalPointer());
        if (item != NULL && 
            !items.contains(item) &&
            item->type() != RTTI_SOUNDBANK) //don't allow duplicates!
        {
            items.push_back(item);
        }
    }

    mWorkspaceModel->removeItems(items);
}



/*********************************
         ProjectTreeView
**********************************/

ProjectTreeView::ProjectTreeView(QWidget *parent) : QTreeView(parent) 
{
#if DROP_INDICATOR_HACK
    mDropIndicator.line = new QWidget(this);
    hideDropIndicator();

    mDropIndicator.line->setAutoFillBackground(true);
    QPalette pal = mDropIndicator.line->palette();
    pal.setColor(mDropIndicator.line->backgroundRole(), Qt::gray);
    mDropIndicator.line->setPalette(pal);
#endif
}

void ProjectTreeView::dragEnterEvent(QDragEnterEvent *evt)
{
    const QMimeData* data = evt->mimeData();
    if (data->hasUrls() || data->hasFormat("application/tree.rows"))
    {
        evt->acceptProposedAction();
    }
    else
    {
        Q_ASSERT(false);
        QTreeView::dragEnterEvent(evt);
    }
}


#if DROP_INDICATOR_HACK ////////////////////////////////////

void ProjectTreeView::hideDropIndicator()
{
    mDropIndicator.line->setGeometry(0, -100, 1, 1);
}


void ProjectTreeView::showDropIndicator(int y)
{
    mDropIndicator.line->setGeometry(0, y, viewport()->width(), 2);
}


bool ProjectTreeView::viewportEvent(QEvent *evt)
{
    if (evt->type() == QEvent::DragMove)
    {
        QDragMoveEvent *de = static_cast<QDragMoveEvent*>(evt);
        if (de->mimeData()->hasFormat("application/tree.rows"))
        {
            QModelIndex index = indexAt(de->pos());
            if (index.isValid()) 
            {
                int ycoord = visualRect(index).top();
                int headerHeight = isHeaderHidden() ? 0 : header()->height();
                showDropIndicator(ycoord + headerHeight);
                mDropIndicator.currentIndex = index;
            }
        }
    }
    else if (evt->type() == QEvent::Drop || evt->type() == QEvent::DragLeave)
    {
        hideDropIndicator();
    }
    return QTreeView::viewportEvent(evt);
}

#endif // DROP_INDICATOR_HACK /////////////////////////////////


void ProjectTreeView::dropEvent(QDropEvent *evt)
{
    const QMimeData* data = evt->mimeData();

    if (data->hasUrls())
    {
        emit filesDropped(data->urls());
    }
    else if(data->hasFormat("application/tree.rows"))
    {
        QList<AbstractItem*> itemList;
        QDataStream stream(&data->data("application/tree.rows"), QIODevice::ReadOnly);
        while (!stream.atEnd())
        {
            AbstractItem *ptr = NULL;
            stream.readRawData((char*)&ptr, sizeof(void*));
            itemList.push_back(ptr);
        }

        QModelIndex realIndex = static_cast<QSortFilterProxyModel*>(model())->mapToSource(mDropIndicator.currentIndex);
        AbstractItem *item = static_cast<AbstractItem*>(realIndex.internalPointer());
        emit itemsDropped(item, itemList);
    }
    else
    {
        Q_ASSERT(false);
        QTreeView::dropEvent(evt);
    }
}



/*********************************
          ProxyTreeModel
**********************************/
bool ProxyTreeModel::filterAcceptsRow(int sourceRow,  const QModelIndex &sourceParent) const
{
    QModelIndex itemIndex = this->sourceModel()->index(sourceRow, 0, sourceParent);
    bool show = checkChildren(itemIndex);
    if (show)
    {
        //mView->setExpanded(this->mapFromSource(itemIndex), true);
        bool a = true;
   } 
    return show;
}


bool ProxyTreeModel::checkChildren(QModelIndex currentIndex) const
{
    QModelIndex childIndex = currentIndex.child(0,0);
    bool result = false;

    if (!childIndex.isValid())
    {
        QString myName = childIndex.data().toString();
        if ((bool)(myName.contains(filterRegExp())))
        {
            result =  true;
        }
    }
    else
    {
        // Check siblings
        int count = 0;

        while(childIndex.isValid())
        {
            result |= checkChildren(childIndex);
            childIndex = childIndex.sibling(++count,0);
        }
    }

    return result;
}


Qt::ItemFlags ProxyTreeModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags defaultFlags = QSortFilterProxyModel::flags(index);

    if (index.isValid())
        return Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled | defaultFlags;
    else
        return Qt::ItemIsDropEnabled | defaultFlags;
}


QMimeData* ProxyTreeModel::mimeData(const QModelIndexList &indexes) const
{
    QMimeData *mimeData = new QMimeData();
    QByteArray encodedData;

    QDataStream stream(&encodedData, QIODevice::WriteOnly);

    foreach (QModelIndex index, indexes) 
    {
        if (index.isValid() && index.column() == 0) //column is irrelivant, just don't allow duplicates
        {
            QModelIndex realIndex = QSortFilterProxyModel::mapToSource(index);
            AbstractItem *item = static_cast<AbstractItem*>(realIndex.internalPointer());
            if (item != NULL) //don't allow duplicates!
            {
                stream.writeRawData((char*)&item, sizeof(void*));
            }
        }
    }

    mimeData->setData("application/tree.rows", encodedData);
    return mimeData;
}


QStringList ProxyTreeModel::mimeTypes() const
{     
    QStringList types;
    // internal drag drops
    types << "application/tree.rows";
    // drag drops from file system
    types << "text/uri-list";
    return types;
}


} //FSBANK