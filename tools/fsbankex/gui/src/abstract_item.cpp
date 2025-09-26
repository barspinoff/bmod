#include "abstract_item.hpp"

#include "workspace.hpp"
#include "sound_bank.hpp" 
#include "xml_stream_iterator.hpp"

#include "logger.hpp"

namespace FSBANK
{
/*static*/ const QString AbstractItem::EMPTY;

#ifdef _GUI

bool AbstractItem::reparent(AbstractItem *newParent, int location)
{
    if (mParent == NULL || 
        newParent == NULL ||
        mParent->type() != newParent->type() ||
        location < 0 )
    {
        Q_ASSERT(false);
        return false;
    }
    if (!mParent->disown(this))
    {
        Q_ASSERT(false);
        return false;
    }
    mParent = NULL;
    if (!newParent->adopt(this, location))
    {
        PRINT_ERR("Internal error: Orphan item!");
        Q_ASSERT(false);
        delete(this);
        return false;
    }
    mParent = newParent;
    makeDirty();

    return true;
}

void AbstractItem::release()
{    
    if (mParent != NULL)
    {
        switch(mType)
        {
        case RTTI_SOURCEFILE:
            return (static_cast<Subsound*>(mParent))
                ->deleteItem(static_cast<SourceFile*>(this));
        case RTTI_SUBSOUND:
            return static_cast<SoundBank*>(mParent)
                ->deleteItem(static_cast<Subsound*>(this));
        case RTTI_SOUNDBANK:
            return static_cast<Workspace*>(mParent)
                ->deleteItem(static_cast<SoundBank*>(this));
        case RTTI_WORKSPACE:
            Q_ASSERT(false);
            return;
        }
    }
    else
    {
        Q_ASSERT(false);
        delete this;
    }
}


#endif //_GUI

template <class Ty_Item>
AbstractItemContainer<Ty_Item>::ItemContainerCleanup::~ItemContainerCleanup()
{
    //clean up all dynamically allocated children
    for(ItemContainer::const_iterator itr = mCont->begin();
        itr != mCont->end();
        ++itr)
    {
        Ty_ItemPtr child = *itr;
        delete child;
    }
}

template <class Ty_Item>
bool AbstractItemContainer<Ty_Item>::serializeChildren(QXmlStreamWriter *writer) const
{
    for(ItemContainer::const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        Ty_ItemPtr child = *itr;
        if (!child->serialize(writer))
        {
            return false;
        }
    }
    return true;
}

template <class Ty_Item>
bool AbstractItemContainer<Ty_Item>::isDirty() const
{    
    for(ItemContainer::const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        Ty_ItemPtr child = *itr;
        if (child->isDirty())
        {
            return true;
        }
    }
    return mDirty;
}

template <class Ty_Item>
void AbstractItemContainer<Ty_Item>::makeClean() 
{    
    for(ItemContainer::const_iterator itr = begin();
        itr != end();
        ++itr)
    {
        Ty_ItemPtr child = *itr;
        child->makeClean();
    }
    mDirty = false;
}

//forward declare template specializations so the compiler can link the functions in this file
template class AbstractItemContainer<SoundBank>;
template class AbstractItemContainer<Subsound>;
template class AbstractItemContainer<SourceFile>;



} //FSBANK