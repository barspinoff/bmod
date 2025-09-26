#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod_compositionconditions.h"
#include "fmod_musicengine.h"
#include "fmod_eventsystemi.h"

namespace FMOD
{

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT AbstractCondition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT Condition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    return FMOD_OK;
}

#endif

void RefCountCondition::retain()
{
	++m_ref;
}

void RefCountCondition::release()
{
	if(--m_ref == 0)
	{
		destroy();
	}
}

void RefCountCondition::destroy()
{
    EventSystem_Memory_Free(this);
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT RefCountCondition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));
    return FMOD_OK;
}

#endif

ParameterCondition::ParameterCondition()
	: m_first(0.0), m_second(0.0), m_parameter(0), m_negated(false)
{

}

FMOD_RESULT ParameterCondition::init( unsigned int paramid )
{
    m_parameter = paramid;

    return FMOD_OK;
}

bool ParameterCondition::isEqualTo( AbstractCondition* other ) const
{
    if(!other || other->type() != type())
    {
        return false;
    }

    ParameterCondition *o = static_cast<ParameterCondition*>(other);
    return 	m_first == o->m_first && m_second == o->m_second && m_parameter == o->m_parameter && m_test == o->m_test && m_negated == o->m_negated;
}

FMOD_RESULT ParameterCondition::evaluate( const MusicState&, bool& result ) const
{
	Parameter *parameter = ParameterRepository::repository()->getParameter(m_parameter);
	if(!parameter)
	{
		return FMOD_ERR_INTERNAL;
	}

	float value = parameter->getValue();

	switch(m_test)
	{
	case IsEqual:
		result = FMOD_FUZZYEQ(value, m_first);
		break;
	case IsLess:
		result = value < m_first;
		break;
	case IsLessInclusive:
		result = value < m_first || FMOD_FUZZYEQ(value, m_first);
		break;
	case IsGreater:
		result = value > m_first;
		break;
	case IsGreaterInclusive:
		result = value > m_first || FMOD_FUZZYEQ(value, m_first);
		break;
	case IsBetween:
		result = value > m_first && value < m_second;
		break;
	case IsBetweenInclusive:
		result = (value > m_first && value < m_second) || FMOD_FUZZYEQ(value, m_first) || FMOD_FUZZYEQ(value, m_second);
		break;
	}

	if(isNegated())
	{
		result = !result;
	}

	return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ParameterCondition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));
    return FMOD_OK;
}

#endif

AbstractCondition* ParameterCondition::clone() const
{
    ParameterCondition* clone = FMOD_Object_Alloc(FMOD::ParameterCondition);
	clone->m_first = m_first;
    clone->m_second = m_second;
    clone->m_parameter = m_parameter;
    clone->m_test = m_test;
    clone->m_negated = m_negated;
    return clone;
}

MusicStateCondition::MusicStateCondition()
	:  m_target_theme(0), m_target_cue(0)
{

}

bool MusicStateCondition::isEqualTo( AbstractCondition* other ) const
{
    if(!other || other->type() != type())
    {
        return false;
    }

    MusicStateCondition *o = static_cast<MusicStateCondition*>(other);
    return	m_test == o->m_test && m_target_theme == o->m_target_theme && m_target_cue == o->m_target_cue;
}

FMOD_RESULT MusicStateCondition::evaluate( const MusicState& state, bool& result ) const
{
	switch(m_test)
	{
	case IsTargetTheme:
		result = state.getThemeStackTop() == m_target_theme;
		break;
    case IsCueActive:
        result = state.isCueActive(m_target_cue);
        break;
	case IsStopping:
		result = state.getThemeStackTop() == 0;
		break;
	}

	return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT MusicStateCondition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));
    return FMOD_OK;
}

#endif

AbstractCondition* MusicStateCondition::clone() const
{
    MusicStateCondition* clone = FMOD_Object_Alloc(FMOD::MusicStateCondition);
    clone->m_test = m_test;
    clone->m_target_theme = m_target_theme;
    clone->m_target_cue = m_target_cue;
    return clone;
}

ConstantCondition::ConstantCondition()
    : m_value(true)
{
}

bool ConstantCondition::isEqualTo( AbstractCondition* other ) const
{
    if(!other || other->type() != type())
    {
        return false;
    }

    ConstantCondition *o = static_cast<ConstantCondition*>(other);
    return	m_value == o->m_value;
}

FMOD_RESULT ConstantCondition::evaluate( const MusicState& state, bool& result ) const
{
    result = m_value;

    return FMOD_OK;
}

#ifdef FMOD_SUPPORT_MEMORYTRACKER

FMOD_RESULT ConstantCondition::getMemoryUsedImpl(MemoryTracker *tracker)
{
    tracker->add(true, FMOD_EVENT_MEMBITS_MUSICSYSTEM, sizeof(*this));
    return FMOD_OK;
}

#endif

AbstractCondition* ConstantCondition::clone() const
{
    ConstantCondition* clone = FMOD_Object_Alloc(FMOD::ConstantCondition);
    clone->m_value = m_value;
    return clone;
}

}

#endif
