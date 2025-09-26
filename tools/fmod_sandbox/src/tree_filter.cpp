
#include "tree_filter.h"

TreeFilter::TreeFilter(QObject *parent) : QSortFilterProxyModel(parent)
{
}

bool TreeFilter::filterAcceptsRow(int sourceRow,  const QModelIndex &sourceParent) const
{
    QModelIndex itemIndex = this->sourceModel()->index(sourceRow, 0, sourceParent);
    bool show = checkChildren(itemIndex);
    if (show)
    {
        //mView->setExpanded(this->mapFromSource(itemIndex), true);
    }
    return show;
}


bool TreeFilter::checkChildren(QModelIndex currentIndex) const
{
    QModelIndex childIndex = currentIndex.child(0,0);
    bool result = false;
        
    QString myName = currentIndex.data().toString(); //PAS

    if (!childIndex.isValid())
    {
        //QString myName = childIndex.data().toString();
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