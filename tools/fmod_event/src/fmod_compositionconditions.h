#ifndef _FMOD_COMPOSITIONCONDITIONS_H
#define _FMOD_COMPOSITIONCONDITIONS_H

#include "fmod_settings.h"

#ifdef FMOD_EVENT_SUPPORT_MUSICSYSTEM

#include "fmod.hpp"

#ifndef _FMOD_MEMORYTRACKER_H
#include "fmod_memorytracker.h"
#endif

namespace FMOD
{

class MusicState;

class AbstractCondition
{
    DECLARE_MEMORYTRACKER

public:
	virtual ~AbstractCondition() { }

	virtual int type() const = 0;
    virtual bool isEqualTo( AbstractCondition* other ) const = 0;
	virtual FMOD_RESULT evaluate( const MusicState&, bool& result ) const = 0;

    virtual void retain() = 0;
	virtual void release() = 0;
    virtual AbstractCondition* clone() const = 0;
};

class Condition
{
    DECLARE_MEMORYTRACKER

public:
	Condition();
	Condition( AbstractCondition* condition );
	Condition( const Condition& other );
	
	~Condition();

	const AbstractCondition* getAbstractCondition() const { return m_condition; }

	bool isValid() const { return m_condition != 0; }
	FMOD_RESULT evaluate( const MusicState& state, bool& result ) const;

	Condition& operator=( const Condition& other );

    bool operator==( const Condition& other ) const { return (isValid() && m_condition->isEqualTo(other.m_condition)) || (!isValid() && !other.isValid()); }
    bool operator!=( const Condition& other ) const { return !(*this == other); }

private:
	AbstractCondition *m_condition;
};

inline Condition::Condition()
	: m_condition(0)
{ }

inline Condition::Condition( AbstractCondition* condition )
	: m_condition(condition)
{
	if(isValid())
	{
		m_condition->retain();
	}
}

inline Condition::Condition( const Condition& other )
	: m_condition(other.m_condition)
{
	if(isValid())
	{
		m_condition->retain();
	}
}

inline Condition::~Condition()
{
	if(isValid())
	{
		m_condition->release();
	}
}

inline FMOD_RESULT Condition::evaluate( const MusicState& state, bool& result ) const
{
	if(isValid())
	{
		return m_condition->evaluate(state, result);
	}

	result = true;
	return FMOD_OK;
}

inline Condition& Condition::operator=( const Condition& other )
{
	if(isValid())
	{
		m_condition->release();
	}

	m_condition = other.m_condition;

	if(isValid())
	{
		m_condition->retain();
	}

	return *this;
}

class RefCountCondition : public AbstractCondition
{
    DECLARE_MEMORYTRACKER

public:
    RefCountCondition()
        : m_ref(1)
    { }

	// AbstractCondition
    void retain();
    void release();

private:
    void destroy();

	unsigned int m_ref;
};

class ParameterCondition : public RefCountCondition
{
    DECLARE_MEMORYTRACKER

public:
	enum { Type = 0x01 };
	enum Test { IsEqual, IsGreater, IsGreaterInclusive, IsLess, IsLessInclusive, IsBetween, IsBetweenInclusive };

	ParameterCondition();

    FMOD_RESULT init(unsigned int paramid);

	unsigned int getParameter() const { return m_parameter; }
	
	void setTest( Test test ) { m_test = test; }
	Test getTest() const { return m_test; }

	void setNegated( bool negated ) { m_negated = negated; }
	bool isNegated() const { return m_negated; }

	void setFirstArgument( float first ) { m_first = first; }
	float getFirstArgument() const { return m_first; }

	void setSecondArgument( float second ) { m_second = second; }
	float getSecondArgument() const { return m_second; }

	// AbstractCondition
    bool isEqualTo( AbstractCondition* other ) const;
	int type() const { return Type; }
	FMOD_RESULT evaluate( const MusicState&, bool& result ) const;
    AbstractCondition* clone() const;

private:
	float m_first, m_second;
	unsigned int m_parameter;
	Test m_test;
	bool m_negated;
};

class MusicStateCondition : public RefCountCondition
{
    DECLARE_MEMORYTRACKER

public:
	enum { Type = 0x02 };
	enum Test { IsTargetTheme, IsCueActive, IsStopping };

	MusicStateCondition();

	void setTest( Test test ) { m_test = test; }
	Test getTest() const { return m_test; }

	void setTargetTheme( unsigned int id ) { m_target_theme = id; }
	unsigned int getTargetTheme() const { return m_target_theme; }

	void setTargetCue( unsigned int id ) { m_target_cue = id; }
	unsigned int getTargetCue() const { return m_target_cue; }

	// AbstractCondition
    bool isEqualTo( AbstractCondition* other ) const;
	int type() const { return Type; }
	FMOD_RESULT evaluate( const MusicState& state, bool& result ) const;
    AbstractCondition* clone() const;

private:
	Test m_test;
	unsigned int m_target_theme;
	unsigned int m_target_cue;
};

class ConstantCondition : public RefCountCondition
{
    DECLARE_MEMORYTRACKER

public:
	enum { Type = 0x03 };

	ConstantCondition();

	void setValue( bool value ) { m_value = value; }
	bool getValue() const { return m_value; }

	// AbstractCondition
    bool isEqualTo( AbstractCondition* other ) const;
	int type() const { return Type; }
	FMOD_RESULT evaluate( const MusicState& state, bool& result ) const;
    AbstractCondition* clone() const;

private:
	bool m_value;
};

}

#endif

#endif // _FMOD_COMPOSITIONCONDITIONS_H
