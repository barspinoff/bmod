#ifndef SOUND_EMITTER_LIST_WIDGET_H
#define SOUND_EMITTER_LIST_WIDGET_H

#include <QWidget>

class QStandardItemModel;
class QListView;
class QSortFilterProxyModel;
class QLineEdit;
class QItemSelectionModel;
class QItemSelection;
class SearchField;
class QPushButton;

class SoundEmitterListWidget : public QWidget
{
    Q_OBJECT

private slots:
    void slotUpdateFilter();
    void slotUpdateRealWorldSelection(const QItemSelection &selected);
    void slotUpdateViewSelection();
    void slotSortList();
    void slotStopAll();

public:
    SoundEmitterListWidget(QWidget *parent = 0);
    ~SoundEmitterListWidget();

    QAction                 *actionLookAtSoundEmitter;
    QAction                 *actionDeleteSoundEmitter;
    QAction                 *actionSortList;
    
private:
    void contextMenuEvent   (QContextMenuEvent *event);
    bool createActions      ();
    void keyReleaseEvent(QKeyEvent *evt);


    bool                     mUserModification;
    QStandardItemModel      *mSoundEmitterListModel;
    QItemSelectionModel     *mSelectionModel;
    QSortFilterProxyModel   *mFilteredModel;
    QListView               *mListView;
    SearchField             *mFilterText;
    QPushButton             *mStopAllButton;


};


#endif