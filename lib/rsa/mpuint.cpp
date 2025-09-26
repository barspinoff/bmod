#include <stdio.h>

#include "mpuint.h" 
#include "fmod_memory.h" 

// TODO: Add big-endian support to read/write

FMOD_RESULT mpuint::lasterror = FMOD_OK;

FMOD_RESULT mpuint::getLastError()
{
    FMOD_RESULT fmodresult = lasterror;
    lasterror = FMOD_OK;
    return fmodresult;
}

mpuint::~mpuint()
{
    if(value)
    {
        FMOD_Memory_Free(value);
        value = 0;
        temp = 0;
    }
}

FMOD_RESULT mpuint::init(unsigned int len)
{
    value = (unsigned short*)FMOD_Memory_Alloc(2 * len * sizeof(unsigned short));
    if(!value)
    {
        return FMOD_ERR_MEMORY;
    }
    temp = value + len;
    length = len;

    return FMOD_OK;
}

FMOD_RESULT mpuint::init(const mpuint &n) 
{
    FMOD_RESULT fmodresult = FMOD_OK;

    if((fmodresult = init(n.length)) != FMOD_OK)
    {
        return fmodresult;
    }

    for(unsigned int i = 0; i < length; ++i)
    {
        value[i] = n.value[i];
    }

    return fmodresult;
}

FMOD_RESULT mpuint::release()
{
    if(value)
    {
        FMOD_Memory_Free(value);
        value = 0;
        temp = 0;
    }

    FMOD_Memory_Free(this);

    return FMOD_OK;
}

void mpuint::operator = (const mpuint &n)
{
    unsigned int i;

    for(i = 0; i < length && i < n.length; ++i)
    {
        value[i] = n.value[i];
    }
    for(; i < length; ++i)
    {
        value[i] = 0;
    }
    for(; i < n.length; ++i)
    {
        if(n.value[i] != 0)
        {
            lasterror = FMOD_ERR_INTERNAL; // overflow
            return;
        }
    }
}

void mpuint::operator = (unsigned short n)
{
    value[0] = n;
    for(unsigned int i = 1; i < length; ++i)
    {
        value[i] = 0;
    }
}

void mpuint::operator += (const mpuint &n)
{
    unsigned int i;
    unsigned int carry = 0;

    for(i = 0; i < length; ++i)
    {
        unsigned int sum = value[i] + (i < n.length ? n.value[i] : 0) + carry;
        value[i] = sum;
        carry = sum >> 16;
    }
    if(carry != 0)
    {
        lasterror = FMOD_ERR_INTERNAL; // overflow
        return;
    }
    for(; i < n.length; ++i)
    {
        if(n.value[i] != 0)
        {
            lasterror = FMOD_ERR_INTERNAL; // overflow
            return;
        }
    }
}

void mpuint::operator += (unsigned short n)
{
    value[0] += n;
    if(value[0] < n)
    {
        for(unsigned int i = 1; i < length; ++i)
        {
            if(++value[i] != 0)
            {
                return;
            }
        }
        lasterror = FMOD_ERR_INTERNAL; // overflow
    }
}

void mpuint::operator -= (const mpuint &n)
{
    unsigned int i;
    unsigned int borrow = 0;

    for(i = 0; i < length; ++i)
    {
        unsigned int subtrahend = (i < n.length ? n.value[i] : 0) + borrow;
        borrow = (unsigned int)(value[i]) < subtrahend;
        value[i] -= subtrahend;
    }
    if(borrow != 0)
    {
        lasterror = FMOD_ERR_INTERNAL; // overflow
        return;
    }
    for(; i < n.length; ++i)
    {
        if(n.value[i] != 0)
        {
            lasterror = FMOD_ERR_INTERNAL; // overflow
            return;
        }
    }
}

void mpuint::operator -= (unsigned short n)
{
    if (value[0] >= n)
    {
        value[0] -= n;
    }
    else
    {
        value[0] -= n;
        for(unsigned int i = 1; i < length; ++i)
        {
            if(--value[i] != 0xFFFF)
            {
                return;
            }
        }
        lasterror = FMOD_ERR_INTERNAL; // overflow
    }
}

void mpuint::operator *= (const mpuint &n)
{
    unsigned int i;

    for(i = 0; i < length; ++i)
    {
        temp[i] = value[i];
        value[i] = 0;
    }
    for(i = 0; i < length; i++)
    {
        for(unsigned int j = 0; j < n.length; ++j)
        {
            unsigned int product = temp[i] * n.value[j];
            unsigned k = i + j;
            while(product != 0)
            {
                if(k >= length)
                {
                    lasterror = FMOD_ERR_INTERNAL; // overflow
                    return;
                }
                product += value[k];
                value[k] = product;
                product >>= 16;
                ++k;
            }
        }
    }
}

void mpuint::operator *= (unsigned short n)
{
    unsigned int product = 0;

    for(unsigned int i = 0; i < length; ++i)
    {
        product += n * value[i];
        value[i] = product;
        product >>= 16;
    }
    if(product != 0)
    {
        lasterror = FMOD_ERR_INTERNAL; // overflow
    }
}

unsigned short mpuint::remainder(unsigned short n)
{
    unsigned int i = length;
    unsigned int rem = 0;
    while(i--)
    {
        unsigned int dividend = (unsigned int) rem << 16 | (unsigned int) value[i];
        value[i] = dividend / n;
        rem = dividend % n;
    }
    return rem;
}

void mpuint::operator /= (unsigned short n)
{
    (void)remainder(n);
}

void mpuint::operator %= (unsigned short n)
{
    *this = remainder(n);
}

int mpuint::Compare(const mpuint &n) const
{
    unsigned int i;
    if(length > n.length)
    {
        for(i = length - 1; i >= n.length; --i)
        {
            if(value[i] != 0)
            {
                return 1;
            }
        }
    }
    else if(n.length > length)
    {
        for(i = n.length - 1; i >= length; --i)
        {
            if(n.value[i] != 0)
            {
                return -1;
            }
        }
    }
    else
    {
        i = length - 1;
    }
    while(1)
    {
        if(value[i] > n.value[i]) return 1;
        if(value[i] < n.value[i]) return -1;
        if(i == 0) return 0;
        i--;
    }
}

int mpuint::Compare(unsigned short n) const
{
    for(unsigned int i = length - 1; i >= 1; --i)
    {
        if(value[i] != 0)
        {
            return 1;
        }
    }
    return value[0] > n ? 1 : value[0] < n ? -1 : 0;
}

bool mpuint::IsZero(void) const
{
    for(unsigned int i = 0; i < length; ++i)
    {
        if(value[i] != 0)
        {
            return false;
        }
    }
    return true;
}

char *mpuint::edit(char *s) const
{
    FMOD_RESULT fmodresult;

    mpuint n;
    if((fmodresult = n.init(*this)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return s;
    }

    unsigned int i = 0;

    do
    {
        s[i++] = n.remainder(10) + '0';
    } while (!n.IsZero());

    s[i] = 0;
    for(unsigned int j = 0; --i > j; ++j)
    { 
        char c = s[i]; 
        s[i] = s[j];
        s[j] = c; 
    }
    return s; 
}

bool mpuint::scan(const char *s) 
{ 
    const char *t = s;
    bool found = false;

    while(*t == ' ' || *t == '\t')
    {
        ++t;
    }

    *this = 0;

    while('0' <= *t && *t <= '9')
    { 
        found = true;
        *this *= 10;
        *this += (unsigned short)(*t++ - '0');
    }

    return found;
}

void mpuint::read(const void* data)
{
    const unsigned short* s = (unsigned short*)data;

    for(unsigned int i = 0; i < length; ++i)
    {
        value[i] = *s++;
    }
}

FMOD_RESULT mpuint::read(FILE* file)
{
    for(unsigned int i = 0; i < length; ++i)
    {
        if(fread(&value[i], sizeof(unsigned short), 1, file) != 1)
        {
            return FMOD_ERR_FILE_EOF;
        }
    }
    return FMOD_OK;
}

void mpuint::write(void* data)
{
    unsigned short* s = (unsigned short*)data;

    for(unsigned int i = 0; i < length; ++i)
    {
        *s++ = value[i];
    }
}

FMOD_RESULT mpuint::write(FILE* file)
{
    for(unsigned int i = 0; i < length; ++i)
    {
        if(fwrite(&value[i], sizeof(unsigned short), 1, file) != 1)
        {
            return FMOD_ERR_FILE_EOF;
        }
    }
    return FMOD_OK;
}

void mpuint::shift(unsigned bit)
{
    for(unsigned int i = 0; i < length; ++i)
    {
        unsigned int x = value[i] << 1 | bit;
        value[i] = x;
        bit = x >> 16;
    }
    if(bit != 0)
    {
        lasterror = FMOD_ERR_INTERNAL; // overflow
    }
} 


void mpuint::Divide(const mpuint &dividend, const mpuint &divisor, mpuint &quotient, mpuint &remainder)
{
    if (divisor.IsZero())
    {
        lasterror = FMOD_ERR_INTERNAL; // overflow
        return;
    }
    remainder = 0;
    quotient = 0;
    unsigned int i = dividend.length;
    while(i--)
    {
        unsigned bit = 16;
        while(bit--)
        { 
            remainder.shift(dividend.value[i] >> bit & 1);
            if(divisor <= remainder) 
            { 
                quotient.shift(1);
                remainder -= divisor; 
            } 
            else
            {
                quotient.shift(false);
            }
        }
    }
} 

void mpuint::operator /= (const mpuint &n) 
{ 
    FMOD_RESULT fmodresult;

    mpuint remainder;
    mpuint dividend;

    if((fmodresult = remainder.init(n.length)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }
    if((fmodresult = dividend.init(*this)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }

    Divide(dividend, n, *this, remainder);
} 

void mpuint::operator %= (const mpuint &n)
{
    FMOD_RESULT fmodresult;

    mpuint quotient;
    mpuint dividend;

    if((fmodresult = quotient.init(length)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }
    if((fmodresult = dividend.init(*this)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }

    Divide(dividend, n, quotient, *this);
}

void mpuint::operator ^= (const mpuint &n) 
{
    for (unsigned int i = 0; i < length; i++)
    {
        value[i] ^= n.value[i];
    }
}

// optimised version of %=
void mpuint::modulo(const mpuint &n, mpuint &temp1, mpuint &temp2)
{
    temp2 = *this;

    Divide(temp2, n, temp1, *this);
}


void mpuint::Power(const mpuint &base, const mpuint &exponent, const mpuint &modulus, mpuint &result)
{
    FMOD_RESULT fmodresult;

    mpuint r;
    if((fmodresult = r.init(2 * base.length + 1)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }

    mpuint n;
    mpuint temp1;
    mpuint temp2;
    if((fmodresult = n.init(r.length)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }
    if((fmodresult = temp1.init(r.length)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }
    if((fmodresult = temp2.init(r.length)) != FMOD_OK)
    {
        lasterror = fmodresult;
        return;
    }

    r = 1;
    bool one = true;

    unsigned int i = exponent.length;
    while(i--)
    {
        unsigned int bit = 1 << 15;
        do
        {
            if(!one)
            {
                n = r;
                r *= n;
                r.modulo(modulus, temp1, temp2);
            }
            if(exponent.value[i] & bit)
            {
                r *= base;
                r.modulo(modulus, temp1, temp2);
                one = false;
            }
            bit >>= 1;
        } while(bit != 0);
    }
    result = r;
}

void mpuint::dump() const
{
    for(unsigned int i = 0; i < length; i++)
    {
        printf(" %x", value[i]);
    }
    putchar('\n');
}
