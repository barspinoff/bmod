#ifndef _MPUINT_H
#define _MPUINT_H

#include <stdio.h>
#include "fmod.h"

extern void numeric_overflow(void);

class mpuint
{
public:
    mpuint() : value(0), length(0) {}
    ~mpuint();

    FMOD_RESULT init(unsigned int len);
    FMOD_RESULT init(const mpuint &);
    FMOD_RESULT release();

    unsigned short *value;
    unsigned int length;

    bool IsZero(void) const;
    int Compare(const mpuint &) const;
    int Compare(unsigned short) const;
    void operator = (const mpuint &);
    void operator = (unsigned short);
    void operator += (const mpuint &);
    void operator += (unsigned short);
    void operator -= (const mpuint &);
    void operator -= (unsigned short);
    void operator *= (const mpuint &);
    void operator *= (unsigned short);
    void operator /= (const mpuint &);
    void operator /= (unsigned short);
    void operator %= (const mpuint &);
    void operator %= (unsigned short);
    void operator ^= (const mpuint &);
    static void Divide(const mpuint &, const mpuint &, mpuint &, mpuint &);
    void modulo(const mpuint &, mpuint &, mpuint &);
    char *edit(char *) const;
    bool scan(const char *);
    void dump() const;
    void read(const void* data);
    FMOD_RESULT read(FILE* file);
    void write(void* data);
    FMOD_RESULT write(FILE* file);
    bool operator == (const mpuint &n) const {return Compare(n) == 0;}
    bool operator != (const mpuint &n) const {return Compare(n) != 0;}
    bool operator >  (const mpuint &n) const {return Compare(n) >  0;}
    bool operator >= (const mpuint &n) const {return Compare(n) >= 0;}
    bool operator <  (const mpuint &n) const {return Compare(n) <  0;}
    bool operator <= (const mpuint &n) const {return Compare(n) <= 0;}
    bool operator == (unsigned short n) const {return Compare(n) == 0;}
    bool operator != (unsigned short n) const {return Compare(n) != 0;}
    bool operator >  (unsigned short n) const {return Compare(n) >  0;}
    bool operator >= (unsigned short n) const {return Compare(n) >= 0;}
    bool operator <  (unsigned short n) const {return Compare(n) <  0;}
    bool operator <= (unsigned short n) const {return Compare(n) <= 0;}
    static void Power(const mpuint &, const mpuint &, const mpuint &, mpuint &);

    static FMOD_RESULT getLastError();

private:
    unsigned short remainder(unsigned short);
    void shift(unsigned);

    static FMOD_RESULT lasterror;

    unsigned short *temp;
};

#endif
