#include "sound_emitter_list_widget.h"
#include "sound_manager.h"

#include <QVBoxLayout>
#include <QItemSelectionModel>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QListView>
#include <QMenu>
#include <QAction>
#include <QContextMenuEvent>
#include <QPushButton>
#include "collapsible_subsection.h" //only for SearchField


SoundEmitterListWidget::SoundEmitterListWidget(QWidget *parent) : QWidget(parent)
{
    mSoundEmitterListModel = SoundManager::getSingleton()->getSoundEmitterList();
    
    mFilteredModel = new QSortFilterProxyModel;
    mFilteredModel->setSourceModel(mSoundEmitterListModel);
    mFilteredModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    /*
        Create Widget
    */
    QVBoxLayout *layout = new QVBoxLayout();

    // Create Text Entry Box
    mFilterText = new SearchField();
    layout->addWidget(mFilterText);
    
    // Create Sound Emitter List View
    mListView = new QListView();
    mListView->setModel(mFilteredModel);
    mListView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mListView->setDragDropMode(QAbstractItemView::NoDragDrop);
    layout->addWidget(mListView);
    
    mStopAllButton = new QPushButton(tr("Stop All"));
    layout->addWidget(mStopAllButton);

    mSelectionModel = mListView->selectionModel();

    createActions();
    connect(mFilterText,    SIGNAL( textChanged(const QString &) ), this, SLOT( slotUpdateFilter() ));
    connect(SoundManager::getSingleton(), SIGNAL(selectionChanged()), this, SLOT(  slotUpdateViewSelection() ));
    connect(mSelectionModel, SIGNAL(  selectionChanged ( const QItemSelection &, const QItemSelection & ) ), this, SLOT( slotUpdateRealWorldSelection( const QItemSelection & ) ));
    connect(actionSortList, SIGNAL( triggered() ), this, SLOT( slotSortList() ));
    connect(mListView, SIGNAL(doubleClicked(QModelIndex)), actionLookAtSoundEmitter, SLOT(trigger()));
    connect(mStopAllButton, SIGNAL(clicked()), this, SLOT(slotStopAll()) );
    
    
    mUserModification = true;
    setLayout(layout);
    
    this->setMinimumSize(150,250);

}



SoundEmitterListWidget::~SoundEmitterListWidget()
{
}


void SoundEmitterListWidget::slotUpdateFilter()
{
    mFilteredModel->setFilterFixedString( mFilterText->getText() );
}

void SoundEmitterListWidget::slotUpdateRealWorldSelection(const QItemSelection &selected)
{   
    if (mUserModification && mSelectionModel->hasSelection())
    {
        QModelIndex index = mFilteredModel->mapToSource(selected.indexes()[0]);
        QString emitterName = mSoundEmitterListModel->itemFromIndex(index)->text();
        SoundEmitter *selectedSoundEmitter = SoundManager::getSingleton()->getSoundEmitterByName(emitterName);
        SoundManager::getSingleton()->setSelectedSoundEmitter(selectedSoundEmitter);
    }
}


void SoundEmitterListWidget::slotUpdateViewSelection() // check if mSelected = 0?
{
    QString name;
    SoundEmitter *selectedSoundEmitter = SoundManager::getSingleton()->getSelectedSoundEmitter();
    
    mSelectionModel->clear();
    
    if (selectedSoundEmitter)
    {
        selectedSoundEmitter->getName(&name);
        QStandardItem *item = mSoundEmitterListModel->findItems(name).at(0);
        QModelIndex index = mSoundEmitterListModel->indexFromItem(item);
        index = mFilteredModel->mapFromSource(index);

        mUserModification = false;
        mSelectionModel->setCurrentIndex(index, QItemSelectionModel::SelectCurrent);
        mUserModification = true;
    }
}


bool SoundEmitterListWidget::createActions()
{
    actionLookAtSoundEmitter = new QAction("&Look at", this);
    actionLookAtSoundEmitter->setStatusTip("Set the camera to look at selected sound emitter");
    //actionLookAtSoundEmitter->setShortcut(tr("Ctrl+F"));
    //actionLookAtSoundEmitter->setShortcutContext(Qt::ApplicationShortcut);

    actionDeleteSoundEmitter = new QAction("&Delete", this);
    actionDeleteSoundEmitter->setStatusTip("Delete the selected sound emitter");
    //actionDeleteSoundEmitter->setShortcut(QKeySequence::Delete);

//Note: connections for these actions are created in main_form    


    actionSortList = new QAction("&Sort", this);
    actionSortList->setStatusTip("Alpahbetically sort list");

    return true;
}


void SoundEmitterListWidget::contextMenuEvent(QContextMenuEvent *event)
{ 
    QMenu menu(this);

    if (mSelectionModel->hasSelection())
    {
        bool is2D, isHeadRelative;
        SoundEmitter *selectedSoundEmitter = SoundManager::getSingleton()->getSelectedSoundEmitter();
        selectedSoundEmitter->getIs2D(&is2D);
        selectedSoundEmitter->getIsHeadRelative(&isHeadRelative);

        if (!(is2D || isHeadRelative))
        {
            menu.addAction(actionLookAtSoundEmitter);
        }
        menu.addAction(actionDeleteSoundEmitter);
    }
    else
    {
        menu.addAction(actionSortList);
    }
    
    menu.exec(event->globalPos());
}

void SoundEmitterListWidget::slotSortList()
{
    mFilteredModel->sort(0, Qt::AscendingOrder);
}

void SoundEmitterListWidget::keyReleaseEvent(QKeyEvent *evt)
{
    if (evt->key() == Qt::Key_Delete)
    {
        actionDeleteSoundEmitter->trigger();
    }
}

void SoundEmitterListWidget::slotStopAll()
{
    SoundManager::getSingleton()->stopAll();
}