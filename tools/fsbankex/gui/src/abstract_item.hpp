#ifndef ABSTRACT_ITEM_HPP
#define ABSTRACT_ITEM_HPP

#include "utility_functions.hpp"

#include <QVariant>
#include "fmod.h" //for FMOD_SOUND_FORMAT

class QXmlStreamWriter;

namespace FSBANK
{
    class XmlStreamIterator;

    typedef enum 
    {
        RTTI_SOURCEFILE = 0,
        RTTI_SUBSOUND,
        RTTI_SOUNDBANK,
        RTTI_WORKSPACE
    } RTTI_TYPE;

    /*
        This enum must match the header names defined in the WorkspaceModel ctor!!!
    */
    typedef enum COMLUMNDATA
    {
        COLUMNDATA_FILE_NAME = 0,
        COLUMNDATA_FILE_SAMPLERATE,
        COLUMNDATA_FILE_FORMAT,
        COLUMNDATA_FILE_TYPE,
        COLUMNDATA_FILE_SIZECURRENT,
        //COLUMNDATA_FILE_SIZEESTIMATE,
        COLUMNDATA_FILE_LOCATION,

        COLUMNDATA_LENGTH_MS,
        COLUMNDATA_CHANNEL_COUNT,
        //COLUMNDATA_SUBSOUND_INDEX,

        COLUMNDATA_MAX
    }COMLUMNDATA;


    class Serializable
    {
    public:
        Serializable() :  mDirty(true) { }
        virtual bool serialize(QXmlStreamWriter *writer) const  PURE;
        virtual bool deserialize(XmlStreamIterator &itr)        PURE;
        virtual bool isDirty() const { return mDirty; }
        virtual void makeClean() { mDirty = false; }
        template <typename Ty>
        void setMember(Ty& member, const Ty& newValue)
        {
            if (member != newValue)
            {
                member = newValue;
                makeDirty();
            }
        }

    protected:
        void makeDirty() { mDirty = true; }
        
        bool mDirty;
    };

/******************************************************************************

    AbstractItem
    -----------------

        Abstract base class for all items in model to inherit from

        It contains:
            * interface required for interacting with a QTreeView
            * interface required for serialization/deserialization

*******************************************************************************/

    class AbstractItem : public Serializable
    {
    public:
        AbstractItem* parent() { return mParent; }

        void release();
#ifdef _GUI
        // RTTI
        RTTI_TYPE type() { return mType; }
        bool reparent(AbstractItem *newParent, int location);
        virtual bool disown(AbstractItem *child)              { Q_ASSERT(false); return false; }
        virtual bool adopt(AbstractItem *child, int location) { Q_ASSERT(false); return false; }

        /*
            QTreeView interface
        */
        //abstract interface for getting current item's row from parent
        virtual int rowOf(const AbstractItem* child) const PURE;
        
        /* access children */
        virtual int childCount() const                PURE;
        virtual AbstractItem* child(int row) const    PURE;
        virtual void appendChild(AbstractItem *child) PURE;

        /* column data */
        virtual const QString& fileName()         const { return EMPTY; }
        virtual const QString& fileType()         const { return EMPTY; }
        virtual float          fileSizeCurrent()  const { return 0; }
        virtual float          fileSizeEstimate() const { return 0; }
        virtual const QString& fileLocation()     const { return EMPTY; }
        virtual int            sampleRate()       const { return 0; }
        virtual FMOD_SOUND_FORMAT format()        const { return FMOD_SOUND_FORMAT_NONE; }
        virtual int            length_ms()        const { return 0; }
        virtual int            channelCount()     const { return 0; }

        virtual int            subsoundIndex()    const { return 0; }
        virtual int            subsoundQuality()  const { return 0; }

        QVariant data(int column) const
        {
            int   iVal = 0;
            float fVal = 0.f;
            FMOD_SOUND_FORMAT eFmt = FMOD_SOUND_FORMAT_NONE;

            switch (column)
            {
            case COLUMNDATA_FILE_NAME:
                return fileName();

            case COLUMNDATA_FILE_TYPE:
                return fileType();

            case COLUMNDATA_FILE_SIZECURRENT:
                fVal = fileSizeCurrent();
                if (fVal != 0.f)
                    return fVal;
                else
                    return EMPTY;
/*
            case COLUMNDATA_FILE_SIZEESTIMATE:
                iVal = fileSizeEstimate();
                if (iVal != 0)
                    return iVal;
                else
                    return EMPTY;*/
                
            case COLUMNDATA_FILE_LOCATION:
                return fileLocation();

            case COLUMNDATA_FILE_SAMPLERATE:
                iVal = sampleRate();
                if (iVal != 0)
                    return iVal;
                else
                    return EMPTY;

            case COLUMNDATA_FILE_FORMAT:
                eFmt = format();
                if (eFmt != FMOD_SOUND_FORMAT_NONE)
                    return fileFormatToString(eFmt);
                else
                    return EMPTY;

/*            case COLUMNDATA_SUBSOUND_INDEX:
                iVal = subsoundIndex();                
                if (iVal != 0)
                    return iVal;
                else
                    return EMPTY;*/

            case COLUMNDATA_LENGTH_MS:
                iVal = length_ms();
                if (iVal != 0)
                    return iVal;
                else
                    return EMPTY;                

            case COLUMNDATA_CHANNEL_COUNT:
                iVal = channelCount();
                if (iVal != 0)
                    return iVal;
                else
                    return EMPTY;

            default:
                Q_ASSERT(false); //unknown column!
                return EMPTY;
            }
        }

        int row() const 
        {
            if (mParent != NULL)
            {
                return mParent->rowOf(this);
            }
            return 0;
        }
#endif
    protected:        
        AbstractItem(AbstractItem *parent, RTTI_TYPE type) : mParent(parent), mType(type) {}
        static const QString EMPTY;

    private:
        AbstractItem   *mParent;
        const RTTI_TYPE mType;

        AbstractItem(); //hidden!
        AbstractItem(const AbstractItem&); //hidden!
    };



/******************************************************************************

    AbstractItemContainer
    -----------------

        Base class for containers of AbstractItems
        
        This class manages allocations for all children. Subclasses should *ONLY* create children
        through the use of ItemContainer::newItem

*******************************************************************************/

    template <class Ty_Item>
    class AbstractItemContainer : public AbstractItem, public QList<Ty_Item*>
    {
        typedef Ty_Item* Ty_ItemPtr;
        typedef QList<Ty_ItemPtr> ItemContainer;

        class ItemContainerCleanup
        {
        public:
            ItemContainerCleanup(ItemContainer *cont) : mCont(cont) { }
            ~ItemContainerCleanup();
            ItemContainer *mCont;
        };
    public:

        inline Ty_ItemPtr newItem()
        {
            Ty_ItemPtr itemptr = new Ty_Item(this);
            push_back(itemptr);
            return itemptr;
        }

        inline bool disown(Ty_ItemPtr item)
        {
            // this will create an orphan!
            int num = removeAll(item);
            Q_ASSERT(num <= 1);
            return (num != 0);
        }

        inline void deleteItem(Ty_ItemPtr item)
        {
            int num = removeAll(item);
            Q_ASSERT(num == 1);
            delete item;
        }

        virtual int childCount() const
        {
            return ItemContainer::size();
        }

        AbstractItem* child(int row) const
        {
            if (childCount() > row)
            {
                return static_cast<Ty_ItemPtr>( ItemContainer::at(row) );
            }
            else
            {
                return NULL;
            }
        }
            
        void appendChild(AbstractItem *child)
        {
            Ty_ItemPtr itemptr = static_cast<Ty_ItemPtr>(child);
            ItemContainer::append(itemptr);
        }
        
        int rowOf(const AbstractItem *child) const
        {
            const Ty_ItemPtr itemptr = (Ty_ItemPtr)(child); //Note: C style cast due to constness
            return ItemContainer::indexOf(itemptr);
        }

        //drag drop        
        bool disown(AbstractItem *child)
        {
            int num = ItemContainer::removeAll(static_cast<Ty_ItemPtr>(child));
            Q_ASSERT(num == 1);
            return (num != 0);
        }
        bool adopt(AbstractItem *child, int location)
        {   
            ItemContainer::insert(location, static_cast<Ty_ItemPtr>(child));
            return true;
        }

        
        virtual bool isDirty() const;
        virtual void makeClean();

    protected:
        AbstractItemContainer(AbstractItem *parent, RTTI_TYPE type) : AbstractItem(parent, type), mCleanup(this) {}

        bool serializeChildren(QXmlStreamWriter *writer) const;

    private:
        AbstractItemContainer();
        ItemContainerCleanup mCleanup;
    };


} //FSBANK


#endif //ABSTRACT_ITEM_HPP