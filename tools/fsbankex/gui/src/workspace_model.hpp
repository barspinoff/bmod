#ifndef WORKSPACE_MODEL_HPP
#define WORKSPACE_MODEL_HPP

#ifdef _GUI


#include "workspace.hpp"

#include <QAbstractItemModel>
#include <QMimeData> //move to cpp
#include <QStringList> //move to cpp
#include <QList> //move to cpp
#include <QUrl> //move to cpp
#include <QIcon> //move to cpp

#include "logger.hpp" //PAS - temp!!

namespace FSBANK
{
    class ProjectBrowser;
    class Subsound;

    class WorkspaceModel : public QAbstractItemModel
    {
        Q_OBJECT
        friend class ProjectBrowser;
    public:
        WorkspaceModel(QObject *parent = 0) : QAbstractItemModel(parent)
        {
            mHeaderNames[COLUMNDATA_FILE_NAME]         = "Name";
            mHeaderNames[COLUMNDATA_FILE_SAMPLERATE]   = "Sample rate (Hz)";
            mHeaderNames[COLUMNDATA_FILE_FORMAT]       = "Format";
            mHeaderNames[COLUMNDATA_FILE_TYPE]         = "Type";
            mHeaderNames[COLUMNDATA_FILE_SIZECURRENT]  = "Size (Kb)";
            //mHeaderNames[COLUMNDATA_FILE_SIZEESTIMATE] = "Estimated Size";
            mHeaderNames[COLUMNDATA_FILE_LOCATION]     = "Location";

            mHeaderNames[COLUMNDATA_LENGTH_MS]         = "Length (ms)";
            mHeaderNames[COLUMNDATA_CHANNEL_COUNT]     = "Channels";

            //mHeaderNames[COLUMNDATA_SUBSOUND_INDEX]    = "Subsound Index";

            mRoot = &Workspace::instance();
        }

        QVariant data(const QModelIndex &index, int role) const
        {
            if (!index.isValid())
            {
                return QVariant();
            }

            // right align numbers
            if (role == Qt::TextAlignmentRole)
            {
                switch (index.column())
                {
                case COLUMNDATA_FILE_SIZECURRENT:
                //case COLUMNDATA_FILE_SIZEESTIMATE:
                //case COLUMNDATA_SUBSOUND_INDEX:
                    return Qt::AlignRight;
                default:
                    return Qt::AlignLeft;
                }
            }

            AbstractItem *item = static_cast<AbstractItem*>(index.internalPointer());
            if (role == Qt::DisplayRole)
            {
                return item->data(index.column());
            }

            if (role == Qt::DecorationRole &&
                index.column() == COLUMNDATA_FILE_NAME)
            {
                RTTI_TYPE type = item->type();
                switch(type)
                {
                case RTTI_SOURCEFILE:
                    return QIcon(":/treeicon_sourcefile.png");
                case RTTI_SUBSOUND:
                    return QIcon(":/treeicon_subsound.png");
                case RTTI_SOUNDBANK:
                    return QIcon(":/treeicon_bank.png");
                }
            }
            
            /*
            OTHER ROLES WHICH CAN BE IMPEMENTED:

            Qt::BackgroundRole	    QBrush
            Qt::CheckStateRole	    Qt::CheckState
            Qt::DecorationRole	    QIcon and QColor
            Qt::EditRole	        See QItemEditorFactory for details
            Qt::FontRole	        QFont
            Qt::SizeHintRole	    QSize
            Qt::ForegroundRole	    QBrush
            */
            return QVariant();

        }

        Qt::DropActions supportedDropActions() const
        {
            //TODO: allow copy between banks when mutliple banks is supported
            return /*Qt::CopyAction |*/ Qt::MoveAction;
        }

        Qt::ItemFlags flags(const QModelIndex &index) const
        {
            if (!index.isValid())
            {
                return Qt::ItemIsEnabled;
            }

            Qt::ItemFlags flags;
            switch( (reinterpret_cast<AbstractItem*>(index.internalPointer()))->type() )
            {
            case RTTI_SOURCEFILE:
            case RTTI_SUBSOUND:
                flags |= Qt::ItemIsDragEnabled;
            case RTTI_SOUNDBANK:
                flags |= Qt::ItemIsSelectable;
            default:
                flags |= Qt::ItemIsEnabled;
                flags |= Qt::ItemIsDropEnabled;
            }            
      
            return flags;
        }



#if 0 //drag drop functions
        QList<AbstractItem*> getItems(AbstractItem *parent, int first, int count);
        bool removeRows ( int row, int count, const QModelIndex & parent = QModelIndex() );

        void refreshSingleSubsound(Subsound *subsound);
        bool insertRows ( int row, int count, const QModelIndex & parent = QModelIndex() );

        bool setItemData ( const QModelIndex & index, const QMap<int, QVariant> & roles )
        {
            return true;
        }
#endif
        void removeRowInternal(AbstractItem *item);
        void insertRowInternal(AbstractItem *item);
        void refreshSingleSubsound(Subsound *subsound);
        bool moveItemInternal( AbstractItem* item, AbstractItem* newParent, AbstractItem *location );
        
        bool canInterleave( AbstractItem* item1, AbstractItem* item2);


        QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const
        {
            if (orientation == Qt::Horizontal && role == Qt::DisplayRole)
            {
                return mHeaderNames[section];
            }

            return QVariant();
        }

        QModelIndex createIndex(AbstractItem *item)
        {
            if (item == NULL)
            {
                Q_ASSERT(false);
                return QModelIndex();
            }
            return QAbstractItemModel::createIndex(item->row(), 0, item);
        }

        QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const
        {
            AbstractItem *parentItem;

            if (!parent.isValid() || 
                Workspace::instance().isEmpty() ) //hack - is there a better way?
            {
                parentItem = mRoot;
            }
            else
            {
                parentItem = static_cast<AbstractItem*>(parent.internalPointer());
            }

            AbstractItem *childItem = parentItem->child(row);
            if (childItem == NULL)
            {
                return QModelIndex();
            }

            return QAbstractItemModel::createIndex(row, column, childItem);
        }

        QModelIndex parent(const QModelIndex &index) const
        {
            if (!index.isValid() || 
                Workspace::instance().isEmpty() ) //hack - is there a better way?
            {
                return QModelIndex();
            }

            AbstractItem *childItem = static_cast<AbstractItem*>(index.internalPointer());
            AbstractItem *parentItem = childItem->parent();

            if (parentItem == mRoot)
            {
                return QModelIndex();
            }

            return QAbstractItemModel::createIndex(parentItem->row(), 0, parentItem);
        }

        int rowCount(const QModelIndex &parent = QModelIndex()) const
        {
            AbstractItem *parentItem;

            if (!parent.isValid())
            {
                parentItem = mRoot;
            }
            else
            {
                parentItem = static_cast<AbstractItem*>(parent.internalPointer());
            }

            return parentItem->childCount();
        }

        int columnCount(const QModelIndex &parent = QModelIndex()) const
        {
            return mHeaderNames.count();
        }

#if 1
    public slots:
        Subsound* interleaveSubsounds(QList<Subsound*>& subsounds);
        void removeItems(QList<AbstractItem*>& items);
        void moveItems(AbstractItem *dropSite, QList<AbstractItem*> draggedItems);

#endif

    private:
        Workspace *mRoot;
        QMap<int, QString> mHeaderNames;
    };


} //FSBANK


#endif //_GUI

#endif //WORKSPACE_MODEL_HPP