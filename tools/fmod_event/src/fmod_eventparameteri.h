/*
    fmod_eventparmeteri.h - Implementation of data-driven event classes
    Copyright (c), Firelight Technologies Pty, Ltd. 2004-2006.
*/

#ifndef __FMOD_EVENTPARAMETERI_H__
#define __FMOD_EVENTPARAMETERI_H__

#ifndef _FMOD_LINKEDLIST_H
#include "fmod_linkedlist.h"
#endif
#ifndef _FMOD_MEMORY_H
#include "fmod_memory.h"
#endif
#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif
#ifndef _FMOD_EVENTDATAVISITOR_H
#include "fmod_eventdatavisitor.h"
#endif


enum EVENTPARAMETER_LOOP
{
    EVENTPARAMETER_LOOP_OFF,
    EVENTPARAMETER_LOOP_OFF_TERMINATE,
    EVENTPARAMETER_LOOP_ON
};

/*
    Values for EventParameterDef::m_flags
*/
const unsigned int EVENTPARAMETERDEF_FLAGS_PRIMARY            = 0x00000001;
const unsigned int EVENTPARAMETERDEF_FLAGS_LOOP_OFF           = 0x00000002;
const unsigned int EVENTPARAMETERDEF_FLAGS_LOOP_OFF_TERMINATE = 0x00000004;
const unsigned int EVENTPARAMETERDEF_FLAGS_LOOP_ON            = 0x00000008;
const unsigned int EVENTPARAMETERDEF_FLAGS_DISTANCE           = 0x00000010;
const unsigned int EVENTPARAMETERDEF_FLAGS_LISTENER_ANGLE     = 0x00000020;
const unsigned int EVENTPARAMETERDEF_FLAGS_KEYOFF_ON_SILENCE  = 0x00000040;
const unsigned int EVENTPARAMETERDEF_FLAGS_AUTOMATIONDISABLED = 0x00000080;

const unsigned int EVENTPARAMETERDEF_FLAGS_EVENT_ANGLE        = 0x00000030;
const unsigned int EVENTPARAMETERDEF_FLAGS_AUTO_MASK          = 0x00000030;

/*
    Automatic parameter names
*/
const char EVENTPARAMETER_AUTONAME_DISTANCE[]                 = "(distance)";
const char EVENTPARAMETER_AUTONAME_LISTENER_ANGLE[]           = "(listener angle)";
const char EVENTPARAMETER_AUTONAME_EVENT_ANGLE[]              = "(event angle)";

/*
    Values for EventParameterI::m_flags
*/
const unsigned int EVENTPARAMETER_FLAGS_SEEKING               = 0x00000001;
const unsigned int EVENTPARAMETER_FLAGS_DONTRESET             = 0x00000002;
const unsigned int EVENTPARAMETER_FLAGS_JUSTLOOPED            = 0x00000004;
const unsigned int EVENTPARAMETER_FLAGS_UPDATED               = 0x00000008;

const float kEVENTPARAMETER_MIN                               = 0.0f;
const float kEVENTPARAMETER_MAX                               = 1.0f;


namespace FMOD
{
    class EventI;
    class EventEnvelope;
    class EventParameter;
    class EventMemPool;
    class StringRepository;

    class EventParameterDef
    {
        DECLARE_MEMORYTRACKER

        public :

        int                m_refcnt;
        IndexPointer<char> m_name;
        float              m_velocity;
        float              m_rangemin_original;
        float              m_rangemax_original;
        float              m_seekspeed;
        float             *m_sustainpoint;
        int                m_numsustainpoints;
        unsigned int       m_flags;
        int                m_numenvelopes;

        EventParameterDef();

        FMOD_RESULT        init(EventParameterDef *that);
        FMOD_RESULT        release(EventMemPool* pool, StringRepository* repository);

        FMOD_RESULT        accept( EventDataVisitor* visitor );

    };


    class EventParameterI : public LinkedListNode
    {
        DECLARE_MEMORYTRACKER

        private:
        int                findSustainPoint(float start, float end, int *keyoff) const;

        public :

        EventParameterDef *m_def;
        float              m_value;
        float              m_seektarget;
        float              m_oldvalue;
        int                m_keyoff;
        unsigned int       m_flags;
        float              m_rangemin;
        float              m_rangemax;      // Can be changed by EventI::setMinMaxDistance so this can't go in EventParameterDef
        EventEnvelope    **m_envelope;
        EventI            *m_eventi;
        void              *m_userdata;

        EventParameterI();

        FMOD_RESULT        init(EventParameterDef *that);
        FMOD_RESULT        release(EventMemPool* pool);
        FMOD_RESULT        update(unsigned int delta);
        FMOD_RESULT        setValueInternal(float value);
        FMOD_RESULT        checkSustainPoints(bool *found = 0);
        FMOD_RESULT        checkSustainPoints(float start, float end, bool *found = 0);
        static bool        valueOnInterval(float value, float x, float width);
        FMOD_RESULT        onInterval(float x, float width, bool *on);
        FMOD_RESULT        passedInterval(float x, float width, bool *passed);
        // if *range_start != *range_end, the parameter will move
        // if *range_start > *range_end, the parameter will loop
        // if *final_value >= 0, the parameter will stop
        void               predictMovement(float *range_start, float *range_end,
                                           float *final_value) const;
        FMOD_RESULT        flagEnvelopesForUpdate();
        FMOD_RESULT        reset();

        FMOD_RESULT        accept( EventDataVisitor* visitor );

        static FMOD_RESULT validate(EventParameter *eventparameter, EventParameterI **eventparameteri);

        virtual FMOD_RESULT F_API getInfo(int *index, char **name);
        virtual FMOD_RESULT F_API getRange(float *rangemin, float *rangemax);
        virtual FMOD_RESULT F_API setValue(float value);
        virtual FMOD_RESULT F_API getValue(float *value);
        virtual FMOD_RESULT F_API setVelocity(float value);
        virtual FMOD_RESULT F_API getVelocity(float *value);
        virtual FMOD_RESULT F_API setSeekSpeed(float value);
        virtual FMOD_RESULT F_API getSeekSpeed(float *value);
        virtual FMOD_RESULT F_API setUserData(void *userdata);
        virtual FMOD_RESULT F_API getUserData(void **userdata);
        virtual FMOD_RESULT F_API keyOff();
        virtual FMOD_RESULT F_API disableAutomation(bool disable);

        virtual FMOD_RESULT F_API getMemoryInfo(unsigned int memorybits, unsigned int event_memorybits, unsigned int *memoryused, FMOD_MEMORY_USAGE_DETAILS *memoryused_details);
    };
}

#endif
