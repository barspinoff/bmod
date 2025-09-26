
#ifndef TREE_FILTER_H
#define TREE_FILTER_H


#include <QSortFilterProxyModel>
#include <QVector>
class QObject;
class TreeFilterPrivate;

class TreeFilter : public QSortFilterProxyModel
{
    Q_OBJECT
    
public:
    TreeFilter(QObject *parent = 0);

protected:
     bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const;
     bool checkChildren(QModelIndex currentIndex) const;
};





#endif