#ifndef WORKSPACE_HPP
#define WORKSPACE_HPP

#include "abstract_item.hpp"
#include "sound_bank.hpp"
#include "utility_classes.hpp"
#include "settings.hpp"

#include <QList>


namespace FSBANK
{
    class Workspace : public AbstractItemContainer<SoundBank>, public Singleton<Workspace>
    {
    public:

        Workspace(AbstractItem *parent = 0) : AbstractItemContainer(parent, RTTI_WORKSPACE)
        {

        }
        
        bool serialize(QXmlStreamWriter *writer) const { return false; }
        bool deserialize(XmlStreamIterator &itr) { return false; }

        SoundBank* getFirstBank()
        { 
            if (count() == 0)
                return NULL;
            else
                return at(0);
        }

        SoundBank *createSoundBank() { return newItem(); }
        void unloadSoundBank(SoundBank *bank)  { if (bank != NULL) deleteItem(bank); }
        SoundBank *loadSoundBank(const QString& path);
		bool loadFromList(const QString& path, SoundBank* bank);
		bool loadFromXml(const QString& path, SoundBank* bank);
        bool saveSoundBank(const SoundBank *bank, const QString& path);

        bool loadProfile(SoundProfile* profile, const QString& path);
        bool saveProfile(const SoundProfile& profile, const QString& path);

        
        QVariant data(int column) const
        {
            //PAS - workspace has no data?
            return QVariant();
        }
    };
}

#endif //WORKSPACE_HPP