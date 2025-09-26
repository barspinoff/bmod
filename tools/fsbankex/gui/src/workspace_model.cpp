#include "workspace_model.hpp"

#include "project_browser.hpp" //for VIEW_EXPANSION_HACK

#ifdef _GUI

namespace FSBANK
{


void WorkspaceModel::removeRowInternal( AbstractItem* item )
{
#if !VIEW_EXPANSION_HACK
    if (item->type() == RTTI_SOURCEFILE &&
        item->parent()->childCount() == 0)
    { return; } //can't remove src files from single subsounds

    int oldRow = item->row();    
    PRINT_DEBUG("[remove] type:%s row:%d", item->type() == RTTI_SOURCEFILE ? "src" : 
                                           item->type() == RTTI_SUBSOUND ? "subsnd" : 
                                           item->type() == RTTI_SOUNDBANK ? "bank" : 
                                           "unknown" , oldRow);

    QAbstractItemModel::beginRemoveRows(createIndex(item->parent()), oldRow, oldRow);
    QAbstractItemModel::endRemoveRows();
#endif
}

void WorkspaceModel::insertRowInternal( AbstractItem* item )
{
#if !VIEW_EXPANSION_HACK
    if (item->type() == RTTI_SOURCEFILE &&
        item->parent()->childCount() == 0)
    { return; } //don't insert src files from single subsounds

    int newRow = item->row();    
    PRINT_DEBUG("[insert] type:%s row:%d", item->type() == RTTI_SOURCEFILE ? "src" : 
                                           item->type() == RTTI_SUBSOUND ? "subsnd" : 
                                           item->type() == RTTI_SOUNDBANK ? "bank" : 
                                           "unknown" , newRow);

    QAbstractItemModel::beginInsertRows(createIndex(item->parent()), newRow, newRow); 
    QAbstractItemModel::endInsertRows();
#endif
}

void WorkspaceModel::refreshSingleSubsound(Subsound *subsound)
{
#if !VIEW_EXPANSION_HACK
    if (subsound->type() != RTTI_SUBSOUND ||
        subsound->childCount() != 0)
    { return; } //only handle single subsounds

    //remove child row in case it hasn't already been removed
    QAbstractItemModel::beginRemoveRows(createIndex(subsound->first()), 0, 0);
    QAbstractItemModel::endRemoveRows();
#endif
}

bool WorkspaceModel::moveItemInternal( AbstractItem* item, AbstractItem* newParent, AbstractItem *location )
{
    if (item == NULL ||
        newParent == NULL ||
        location == NULL /*||
        row < newParent->childCount()*/ )
    {
        Q_ASSERT(false);
        return false;
    }

#if 1
    //hack! 
    int offset = ( (item->parent() == newParent) && (item->row() < location->row()) ) ? -1 : 0;
#endif

    removeRowInternal(item);
    item->reparent( newParent, location->row() + offset);
    insertRowInternal(item);
    return true;
}

void WorkspaceModel::moveItems(AbstractItem *dropSite, QList<AbstractItem*> draggedItems)
{
    /*
        This is where the magic happens.

        The items which were drag dropped and the item they were dropped onto are
        all stored as AbstractItem* before anything is moved. Then each is added
    */
    if (dropSite == NULL)
    {
     //   Q_ASSERT(false);
        PRINT_DEBUG("drop ignored");
        return;
    }

    /*
        Reparent items
    */
    RTTI_TYPE dropType = dropSite->type();

    if (dropType == RTTI_SOURCEFILE)
    {
        //add to interleaved subsound
        Subsound *newParent = static_cast<Subsound*>(dropSite->parent());            

        foreach(AbstractItem *dragItem, draggedItems)
        {
            if ( !canInterleave(newParent, dragItem) )
            {
                continue; //skip
            }

            RTTI_TYPE dragType = dragItem->type();
            if (dragType == RTTI_SOURCEFILE)
            {
                PRINT_DEBUG("drag:src, drop:src");
                moveItemInternal(dragItem, newParent, dropSite);

                Subsound *oldSubsound = static_cast<Subsound*>(dragItem->parent());
                //if there is only one subsound remaining then it will be shown inline
                if (!oldSubsound->isInterleaved())
                {
                    refreshSingleSubsound(oldSubsound);
                }

                //delete old parent if it's now empty
                if (oldSubsound->isEmpty())
                {
                    removeRowInternal(oldSubsound);
                    static_cast<SoundBank*>(oldSubsound->parent())->deleteItem(oldSubsound);
                }
            }
            else if (dragType == RTTI_SUBSOUND)
            {
                PRINT_DEBUG("drag:sub, drop:src");                
                removeRowInternal(dragItem);

                //move all source files
                Subsound *subsound = static_cast<Subsound*>(dragItem);
                for (int i = 0; i < subsound->size(); ++i)
                {
                    SourceFile *sourceFile = subsound->at(i);                    
                    moveItemInternal(sourceFile, newParent, dropSite);
                }

                // delete the empty subsound
                SoundBank *bank = static_cast<SoundBank*>(subsound->parent());
                bank->deleteItem(subsound);
            }
            else
            {
                Q_ASSERT(false);
                return;
            }
        }        
    }
    else if (dropType == RTTI_SUBSOUND || dropType == RTTI_SOUNDBANK)
    {
        //create or move subsounds
        SoundBank *soundbank = NULL;            
        if (dropType == RTTI_SUBSOUND)  { soundbank = static_cast<SoundBank*>(dropSite->parent()); }
        if (dropType == RTTI_SOUNDBANK) { soundbank = static_cast<SoundBank*>(dropSite); }

        foreach(AbstractItem *dragItem, draggedItems)
        {
            RTTI_TYPE dragType = dragItem->type();
            
            if (dragType == RTTI_SOURCEFILE)
            {
                PRINT_DEBUG("drag:src, drop:sub");

                removeRowInternal(dragItem);

                //store a pointer to the old parent
                Subsound *oldSubsound = static_cast<Subsound*>(dragItem->parent());
                
                //create a subsound and move it to the correct row
                Subsound *newSubsound = soundbank->newEmptySubsound();
                newSubsound->reparent(soundbank, dropSite->row());

                //reparent the srcfile to the new subsound
                dragItem->reparent(newSubsound, 0);

                //if there is only one subsound remaining then it will be shown inline
                if (!oldSubsound->isInterleaved())
                {
                    refreshSingleSubsound(oldSubsound);
                }

                //delete old parent if it's now empty
                if (oldSubsound->isEmpty())
                {
                    removeRowInternal(oldSubsound);
                    static_cast<SoundBank*>(oldSubsound->parent())->deleteItem(oldSubsound);
                }

                //insert the subsound not the sourcefile!
                insertRowInternal(newSubsound);
            }
            else if (dragType == RTTI_SUBSOUND)
            {
                PRINT_DEBUG("drag:sub [%d], drop:sub [%d]", dragItem->row(), dropSite->row());
                //just move the subsound
                moveItemInternal(dragItem, soundbank, dropSite);
            }
            else
            {
                Q_ASSERT(false);
                return;
            }
        }        
    }
    else
    {
        Q_ASSERT(false);
    }

#if VIEW_EXPANSION_HACK
    reset();
#endif

    return; 
}

bool WorkspaceModel::canInterleave( AbstractItem* item1, AbstractItem* item2 )
{
    const int MAX_INTERLEAVED_CHANNELS = 16;

    int totalChannels = item1->channelCount() + item2->channelCount();
    if (totalChannels > MAX_INTERLEAVED_CHANNELS)
    {
        PRINT_ERR("Could not interleave '%s': would exceed maximum of %d interleaved channels", item2->fileName().toAscii().constData(), MAX_INTERLEAVED_CHANNELS);
        return false;
    }

    if (item1->sampleRate() != item2->sampleRate() )
    {
        PRINT_ERR("Could not interleave '%s': files have different samplerates", item2->fileName().toAscii().constData() );
        return false;
    }

    if (item1->format() != item2->format() )
    {
        PRINT_ERR("Could not interleave '%s': files have different samplerates", item2->fileName().toAscii().constData() );
        return false;
    }

    return true;
}

Subsound* WorkspaceModel::interleaveSubsounds(QList<Subsound*>& subsounds)
{
    //todo: rather than taking the first in the list, use the subsound
    //        which the context menu was click on??
    QList<Subsound*>::iterator itr = subsounds.begin();    
    Subsound *interleavedSubsound = *itr;
    SoundBank *bank = static_cast<SoundBank*>(interleavedSubsound->parent());
    ++itr;

    int index = interleavedSubsound->count();
    while(itr != subsounds.end())
    {
        Subsound *sound = (*itr);
        Q_ASSERT(sound->parent() == bank); //PAS
        Q_ASSERT(sound != interleavedSubsound); //PAS

        if ( !canInterleave(interleavedSubsound, sound) )
        {
            ++itr;
            continue; //skip
        }

        //move all subsounds into the parent
#if 1
        int numFiles = sound->count();
        for(int i = 0; i < numFiles; ++i)
        {
            SourceFile *file = sound->at(i);
            removeRowInternal(file);
            file->reparent(interleavedSubsound, index++);
            insertRowInternal(file);
        }

#else //foreach is teh b0rken        
        foreach(Subsound::Ty_ItemPtr file, sound);
        {
            removeRowInternal(file);
            file->reparent(interleavedSubsound, index++);
            insertRowInternal(file);
        }
#endif

        Q_ASSERT( sound->isEmpty() );
        removeRowInternal(sound);
        bank->deleteItem(sound);

        ++itr;
    }
    PRINT_DEBUG("interleaved subsound with %d sourcefiles", index);

#if VIEW_EXPANSION_HACK
    reset();
#endif

    return interleavedSubsound;
}

void WorkspaceModel::removeItems(QList<AbstractItem*>& items)
{
    foreach(AbstractItem *item, items)
    {
        removeRowInternal(item);
        AbstractItem *parent = item->parent();
        item->release();

        if (parent->type() == RTTI_SUBSOUND)
        {
            Subsound *sound = static_cast<Subsound*>(parent);
            if (!sound->isInterleaved())
            {
                // we removed the 2nd last file from an interleaved 
                // making it a single subsound
                removeRowInternal(sound->first());
            }
            if (sound->isEmpty())
            {
                // we removed the last file from a subsound delete
                // the subsound as well
                removeRowInternal(sound);
                sound->release();
            }
        }
    }

#if VIEW_EXPANSION_HACK
    reset();
#endif
}


} //FSBANK


#endif //_GUI