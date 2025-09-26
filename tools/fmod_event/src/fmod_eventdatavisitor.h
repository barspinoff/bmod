#ifndef _FMOD_EVENTDATAVISITOR_H
#define _FMOD_EVENTDATAVISITOR_H

#include "fmod.h"
#include "fmod_settings.h"

namespace FMOD
{

class EventImplSimple;
class EventImplComplex;
class UserProperty;
class EventEnvelopePoint;
class ReverbDef;
class UserProperty;
class SustainPoint;
class CompositionDatastore;
class EventEnvelopeDef;
class EventEnvelopePoint;
class EventProjectI;
class SoundBank;
class EventGroupI;
class SoundDefWaveform;
class SoundDefOscillator;
class SoundDefNull;
class SoundDefProgrammer;
class EventSound;
class EventI;
class EventCategory;
class EventLayer;
class EventParameterI;
class EventEnvelope;
class SoundDef;
class SoundDefDef;
class EventParameterDef;
class EventSoundDef;

#ifdef PLATFORM_WINDOWS
// disable "return type for 'IndexPointer<char>::operator ->' is not a UDT" warnings
#pragma warning(push)
#pragma warning(disable: 4284)
#endif

template<class T>
class IndexPointer
{
public:
    IndexPointer(T* pointer = 0) : mPointer(pointer) { }

    operator T*() const { return mPointer; }
    T* operator->() const { return mPointer; }
    IndexPointer& operator=(T* pointer) { mPointer = pointer; return *this; }

    int& index() { return mIndex; }
    T*& pointer() { return mPointer; }

private:
    // disabled; use &var.index() or &var.pointer() if you want an address
    IndexPointer* operator&() { }

    union
    {
        int mIndex;
        T*  mPointer;
    };
};

#ifdef PLATFORM_WINDOWS
#pragma warning(pop)
#endif

template<class T>
class Lookup
{
public:
    virtual FMOD_RESULT get(int index, T** pointer) const = 0;
};

class EventDataVisitor
{
public:

    FMOD_RESULT visitEventProjectI( EventProjectI* );
    FMOD_RESULT visitSoundBank( SoundBank* );
    FMOD_RESULT visitEventGroupI( EventGroupI* );
    FMOD_RESULT visitEventI( EventI* );
    FMOD_RESULT visitEventImplSimple( EventImplSimple* );
    FMOD_RESULT visitEventImplComplex( EventImplComplex* );
    FMOD_RESULT visitEventCategory( EventCategory* );
    FMOD_RESULT visitEventLayer( EventLayer* );
    FMOD_RESULT visitEventParameterI( EventParameterI* );
    FMOD_RESULT visitEventParameterDef( EventParameterDef* );
    FMOD_RESULT visitUserProperty( UserProperty* );
    FMOD_RESULT visitEventEnvelope( EventEnvelope* );
    FMOD_RESULT visitEventEnvelopeDef( EventEnvelopeDef* );
    FMOD_RESULT visitEventEnvelopePoint( EventEnvelopePoint* );
    FMOD_RESULT visitReverbDef( ReverbDef* );
    FMOD_RESULT visitSoundDef( SoundDef* );
    FMOD_RESULT visitSoundDefDef( SoundDefDef* );
    FMOD_RESULT visitSoundDefWaveform( SoundDefWaveform* );
    FMOD_RESULT visitSoundDefOscillator( SoundDefOscillator* );
    FMOD_RESULT visitSoundDefNull( SoundDefNull* );
    FMOD_RESULT visitSoundDefProgrammer( SoundDefProgrammer* );
    FMOD_RESULT visitEventSound( EventSound* );
    FMOD_RESULT visitEventSoundDef( EventSoundDef* );

protected:
    EventDataVisitor() {}

    virtual FMOD_RESULT visitEventProjectIInternal( EventProjectI* ) = 0;
    virtual FMOD_RESULT visitSoundBankInternal( SoundBank* ) = 0;
    virtual FMOD_RESULT visitEventGroupIInternal( EventGroupI* ) = 0;
    virtual FMOD_RESULT visitEventIInternal( EventI* ) = 0;
    virtual FMOD_RESULT visitEventImplSimpleInternal( EventImplSimple* ) = 0;
    virtual FMOD_RESULT visitEventImplComplexInternal( EventImplComplex* ) = 0;
    virtual FMOD_RESULT visitEventCategoryInternal( EventCategory* ) = 0;
    virtual FMOD_RESULT visitEventLayerInternal( EventLayer* ) = 0;
    virtual FMOD_RESULT visitEventParameterIInternal( EventParameterI* ) = 0;
    virtual FMOD_RESULT visitEventParameterDefInternal( EventParameterDef* ) = 0;
    virtual FMOD_RESULT visitUserPropertyInternal( UserProperty* ) = 0;
    virtual FMOD_RESULT visitEventEnvelopeInternal( EventEnvelope* ) = 0;
    virtual FMOD_RESULT visitEventEnvelopeDefInternal( EventEnvelopeDef* ) = 0;
    virtual FMOD_RESULT visitEventEnvelopePointInternal( EventEnvelopePoint* ) = 0;
    virtual FMOD_RESULT visitReverbDefInternal( ReverbDef* ) = 0;
    virtual FMOD_RESULT visitSoundDefInternal( SoundDef* ) = 0;
    virtual FMOD_RESULT visitSoundDefDefInternal( SoundDefDef* ) = 0;
    virtual FMOD_RESULT visitSoundDefWaveformInternal( SoundDefWaveform* ) = 0;
    virtual FMOD_RESULT visitSoundDefOscillatorInternal( SoundDefOscillator* ) = 0;
    virtual FMOD_RESULT visitSoundDefNullInternal( SoundDefNull* ) = 0;
    virtual FMOD_RESULT visitSoundDefProgrammerInternal( SoundDefProgrammer* ) = 0;
    virtual FMOD_RESULT visitEventSoundInternal( EventSound* ) = 0;
    virtual FMOD_RESULT visitEventSoundDefInternal( EventSoundDef* ) = 0;

};

}


#endif //_FMOD_EVENTDATAVISITOR_H
