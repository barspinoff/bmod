#ifndef _FMOD_TYPES_H
#define _FMOD_TYPES_H

#include "fmod_settings.h"

/*
    Structure packing
*/
#if defined(PLATFORM_PSP)
    #define FMOD_PACKED __attribute__((packed))
    #define FMOD_PACKED_INTERNAL __attribute__((packed))
#elif (defined(PLATFORM_LINUX) || defined(PLATFORM_PS3) || defined(PLATFORM_ANDROID) || defined(PLATFORM_NGP) || \
       defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_3DS) || defined(PLATFORM_NATIVE_CLIENT))
    #define FMOD_PACKED __attribute__((packed))
    #define FMOD_PACKED_INTERNAL
#elif defined(FMOD_SUPPORT_PRAGMAPACK)
    #define FMOD_PACKED
    #define FMOD_PACKED_INTERNAL
#else 
    #error Please specify structure packing method
#endif

/*
    Alignment
*/
#if defined(PLATFORM_PS3)
    #define FMOD_ALIGN16(__var)  __var __attribute__((aligned(16)))
    #define FMOD_ALIGN128(__var) __var __attribute__((aligned(128)))
#elif (defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWSPHONE) || defined(PLATFORM_DURANGO))
    #define FMOD_ALIGN16(__var)  __declspec(align(16)) __var
    #define FMOD_ALIGN128(__var) __declspec(align(128)) __var
#else
    #define FMOD_ALIGN16(__var) __var
    #define FMOD_ALIGN128(__var) __var
#endif

#if defined(PLATFORM_PS3)
    #define FMOD_PPCALIGN16(__var)  __var __attribute__((aligned(16)))
    #define FMOD_PPCALIGN128(__var) __var __attribute__((aligned(128)))
#else
    #define FMOD_PPCALIGN16(__var) __var
    #define FMOD_PPCALIGN128(__var) __var
#endif

/*
    Restrict keyword
*/
#if (defined(PLATFORM_XENON) || defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWSPHONE) || defined(PLATFORM_IPHONE) || defined(PLATFORM_MAC) || \
     defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_ANDROID) || defined(PLATFORM_3DS) || defined(PLATFORM_NGP) || defined(PLATFORM_ORBIS) || defined(PLATFORM_DURANGO))
    #define FMOD_RESTRICT __restrict
#elif defined(PLATFORM_WIIU)
    #define FMOD_RESTRICT restrict
#else
    #define FMOD_RESTRICT
#endif

/*
    Inline keyword
*/
#if (defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWSPHONE) || defined(PLATFORM_XENON) || defined(PLATFORM_DURANGO))
    #define FMOD_INLINE __forceinline
#elif (defined(PLATFORM_LINUX) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_ANDROID) || \
       defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_3DS) || defined(PLATFORM_NGP) ||  defined(PLATFORM_NATIVE_CLIENT) || \
       defined(PLATFORM_WII) || defined(PLATFORM_WIIU) || defined(PLATFORM_PS3) || defined(PLATFORM_ORBIS))
    #define FMOD_INLINE inline
#elif defined(PLATFORM_PSP)
    #define FMOD_INLINE __inline
    #ifdef __SNC__
        typedef int SNQuad __attribute__((mode(VF), aligned(16))); 
    #endif
#else
    #error Please specify an inline type
#endif

/*
    64bit types
*/
#if (defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWSPHONE) || defined(PLATFORM_XENON) || defined(PLATFORM_DURANGO))
    typedef signed __int64 FMOD_SINT64;
    typedef unsigned __int64 FMOD_UINT64;
#elif (defined(PLATFORM_LINUX) || defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_ANDROID) || \
       defined(PLATFORM_BLACKBERRY) || defined(PLATFORM_3DS) || defined(PLATFORM_NGP) || defined(PLATFORM_NATIVE_CLIENT) || \
       defined(PLATFORM_WII) || defined(PLATFORM_WIIU) || defined(PLATFORM_PSP) || defined(PLATFORM_PS3) || defined(PLATFORM_ORBIS))
    typedef signed long long FMOD_SINT64;
    typedef unsigned long long FMOD_UINT64;
#else
    #error Please specify a 64bit type
#endif

#ifdef PLATFORM_64BIT
    typedef FMOD_UINT64 FMOD_UINT_NATIVE;
    typedef FMOD_SINT64 FMOD_SINT_NATIVE;
#else
    typedef unsigned int FMOD_UINT_NATIVE;
    typedef signed int FMOD_SINT_NATIVE;
#endif

typedef union
{
    FMOD_UINT64 mValue;

    #ifdef PLATFORM_ENDIAN_LITTLE
    struct 
    {
        unsigned int mLo;
        unsigned int mHi;
    };
    #else
    struct 
    {
        unsigned int mHi;
        unsigned int mLo;
    };
    #endif
} FMOD_UINT64P;

typedef union
{
    FMOD_SINT64 mValue;

    #ifdef PLATFORM_ENDIAN_LITTLE
    struct 
    {
        unsigned int mLo;
        signed int mHi;
    };
    #else
    struct 
    {
        signed int mHi;
        unsigned int mLo;
    };
    #endif
} FMOD_SINT64P;

/*
    Other types
*/
#ifdef FMOD_SUPPORT_PRAGMAPACK
    #pragma pack(1)
#endif
typedef struct
{
    unsigned char val[3];
} FMOD_PACKED FMOD_INT24;
#ifdef FMOD_SUPPORT_PRAGMAPACK
    #pragma pack()
#endif

/*
    Math functions
*/
#define FMOD_PI        (3.14159265358979323846f)
#define FMOD_PI2       (3.14159265358979323846f * 2.0f)
#define FMOD_PI_2      (3.14159265358979323846f / 2.0f)
#define FMOD_SQRT2      1.41421356237309504880f
#define FMOD_LOG2       0.693147180559945309417f
#define FMOD_FLT_MAX    3.402823466e+38F
#define FMOD_4GIG       4294967296.0f
#define FMOD_SMALLVAL   10e-7

#if defined(PLATFORM_PS3) || defined(PLATFORM_PSP)
    #include <math.h>

    #ifdef PLATFORM_PSP
        #include <libvfpu.h>

        #define FMOD_SIN sceVfpuScalarSin
        #define FMOD_COS(_val) FMOD_SIN(_val + FMOD_PI_2)
        #define FMOD_SQRT sceVfpuScalarSqrt
    #else
        #define FMOD_SIN sinf
        #define FMOD_COS cosf
        #define FMOD_SQRT sqrtf
    #endif

    #define FMOD_SINH sinhf
    #define FMOD_TAN tanf
    #define FMOD_POW powf
    #define FMOD_ACOS acosf
    #define FMOD_ATAN atanf
    #define FMOD_ATAN2 atan2f
    #define FMOD_EXP expf
    #define FMOD_LDEXP ldexpf
    #define FMOD_FABS fabsf
    #define FMOD_LOG logf
    #define FMOD_LOG10 log10f
    #define FMOD_EXP2(_val) powf(2.0f, _val)
    #define FMOD_FMOD fmodf
    #define FMOD_FLOOR floorf
    #define FMOD_FMAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#elif defined(PLATFORM_3DS)
    #include <math.h>
    #include <nn/math.h>

    #define FMOD_SIN nn::math::SinRad
    #define FMOD_SINH sinhf
    #define FMOD_COS nn::math::CosRad
    #define FMOD_TAN nn::math::TanRad
    #define FMOD_SQRT nn::math::FSqrt
    #define FMOD_POW powf
    #define FMOD_ACOS nn::math::AcosRad
    #define FMOD_ATAN nn::math::AtanRad
    #define FMOD_ATAN2 nn::math::Atan2Rad
    #define FMOD_EXP nn::math::FExp
    #define FMOD_LDEXP ldexpf
    #define FMOD_FABS nn::math::FAbs
    #define FMOD_LOG nn::math::FLog
    #define FMOD_LOG10 nn::math::FLog10
    #define FMOD_EXP2(_val) FMOD_POW(2.0f, _val)
    #define FMOD_FMOD nn::math::FMod
    #define FMOD_FLOOR nn::math::FFloor
    #define FMOD_FMAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#elif defined(PLATFORM_NGP)
    #include <libfpu.h>
    #include <math.h>

    #define FMOD_SIN sceFpuSinf
    #define FMOD_SINH (float)sinh
    #define FMOD_COS sceFpuCosf
    #define FMOD_TAN sceFpuTanf
    #define FMOD_SQRT (float)sqrt
    #define FMOD_POW sceFpuPowf
    #define FMOD_ACOS sceFpuAcosf
    #define FMOD_ATAN sceFpuAtanf
    #define FMOD_ATAN2 sceFpuAtan2f
    #define FMOD_EXP sceFpuExpf
    #define FMOD_LDEXP (float)ldexp
    #define FMOD_FABS sceFpuAbsf
    #define FMOD_LOG sceFpuLogf
    #define FMOD_LOG10 sceFpuLog10f
    #define FMOD_FMOD (float)fmod
    #define FMOD_FLOOR (float)floor
    #define FMOD_EXP2 sceFpuExp2f
    #define FMOD_FMAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#elif defined(PLATFORM_XENON)
    #include <math.h>
    #include <xtl.h>

    #define FMOD_SIN (float)sin
    #define FMOD_SINH (float)sinh
    #define FMOD_COS (float)cos
    #define FMOD_TAN (float)tan
    #define FMOD_SQRT (float)sqrt
    #define FMOD_POW (float)pow
    #define FMOD_ACOS (float)acos
    #define FMOD_ATAN (float)atan
    #define FMOD_ATAN2 (float)atan2
    #define FMOD_EXP (float)exp
    #define FMOD_LDEXP (float)ldexp
    #define FMOD_FABS fabsf
    #define FMOD_LOG (float)log
    #define FMOD_LOG10 (float)log10
    #define FMOD_FMOD (float)fmod
    #define FMOD_FLOOR (float)floor
    FMOD_INLINE float FMOD_EXP2(float val)
    {
        __vector4 v_r, v_a = { val, 1.0f, 1.0f, 1.0f };
        v_r = __vexptefp(v_a);
        return v_r.x;
    }
    #define FMOD_FMAX(_a, _b) (float)__fsel((_a) - (_b), (_a), (_b))
#elif (defined(PLATFORM_WINDOWS) || defined(PLATFORM_WINDOWSPHONE)) && defined(PLATFORM_32BIT)
    #include <math.h>

    #define FMOD_SIN (float)sin
    #define FMOD_SINH (float)sinh
    #define FMOD_COS (float)cos
    #define FMOD_TAN (float)tan
    #define FMOD_SQRT (float)sqrt
    #define FMOD_POW (float)pow
    #define FMOD_ACOS (float)acos
    #define FMOD_ATAN (float)atan
    #define FMOD_ATAN2 (float)atan2
    #define FMOD_EXP (float)exp
    #define FMOD_LDEXP (float)ldexp
	#if defined(PLATFORM_X86)
		FMOD_INLINE float FMOD_FABS(float val)
		{
			__asm fld val
			__asm fabs
			__asm fstp val
			return val;
		}
	#else
	#define FMOD_FABS (float)fabsf
	#endif
    #define FMOD_LOG (float)log
    #define FMOD_LOG10 (float)log10
    #define FMOD_FMOD (float)fmod
    #define FMOD_FLOOR (float)floor   
    #define FMOD_EXP2(_val) FMOD_POW(2.0f, _val)
    #define FMOD_FMAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#else
    
    #include <math.h>

    #define FMOD_SIN (float)sin
    #define FMOD_SINH (float)sinh
    #define FMOD_COS (float)cos
    #define FMOD_TAN (float)tan
    #define FMOD_SQRT (float)sqrt
    #define FMOD_POW (float)pow
    #define FMOD_ACOS (float)acos
    #define FMOD_ATAN (float)atan
    #define FMOD_ATAN2 (float)atan2
    #define FMOD_EXP (float)exp
    #define FMOD_LDEXP (float)ldexp
    #define FMOD_FABS fabsf
    #define FMOD_LOG (float)log
    #define FMOD_LOG10 (float)log10
    #define FMOD_FMOD (float)fmod
    #define FMOD_FLOOR (float)floor   
    #define FMOD_EXP2(_val) FMOD_POW(2.0f, _val)
    #define FMOD_FMAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#endif

#define FMOD_SRAND(_seed) (FMOD::gGlobal->gRandomValue = _seed) /* From MSVC CRT code */
#define FMOD_RAND() (((FMOD::gGlobal->gRandomValue = gGlobal->gRandomValue * 214013L  + 2531011L) >> 16) & 0x7fff) /* From MSVC CRT code */
#define FMOD_FUZZYEQ(_a, _b) (FMOD_FABS((_a) - (_b)) < 1e-5)
#define FMOD_ABS(_x) ((_x) < 0 ? -(_x) : (_x))
#define FMOD_MAX(_a, _b) ((_a) > (_b) ? (_a) : (_b))
#define FMOD_MIN(_a, _b) ((_a) < (_b) ? (_a) : (_b))

/*
    Alloca
*/
#define FMOD_alloca alloca

#if (defined(PLATFORM_PS3) || defined(PLATFORM_NATIVE_CLIENT) || defined(PLATFORM_WIIU) || defined(PLATFORM_NGP) || \
       defined(PLATFORM_MAC) || defined(PLATFORM_IPHONE) || defined(PLATFORM_3DS) || defined(PLATFORM_LINUX) || defined(PLATFORM_BLACKBERRY) || \
       (defined(PLATFORM_PSP) && defined(__psp_gcc__)) || (defined(PLATFORM_WII) && defined(__MWERKS__)))
    #include <alloca.h>
#elif defined(PLATFORM_ORBIS)
    #include <stdlib.h>
#else
    #include <malloc.h>
#endif

/*
    Memory copy and clear
*/
#if defined(PLATFORM_PSP)
    #define FMOD_memset sceVfpuMemset
    #define FMOD_memcpy sceVfpuMemcpy
#elif defined(PLATFORM_XENON)
    #define FMOD_memset XMemSet
    #define FMOD_memcpy XMemCpy
#elif defined(PLATFORM_3DS)
    #include <nn/nstd/nstd_String.h>
    #define FMOD_memset memset
    #define FMOD_memcpy nnnstdMemCpy
#elif defined(PLATFORM_LINUX)
    #define FMOD_memset memset
    #define FMOD_memcpy memmove
#else
    #define FMOD_memset memset
    #define FMOD_memcpy memcpy
#endif

/*
    RTTI
*/
#if defined(FMOD_SUPPORT_RTTI)
    #define SAFE_CAST(_type, _obj) dynamic_cast<_type *>(_obj)
#else
    #define SAFE_CAST(_type, _obj) static_cast<_type *>(_obj)
#endif

/*
    Helper macros
*/
#define CHECK_RESULT(_x) { FMOD_RESULT _result = (_x); if (_result != FMOD_OK) { return _result; } }
#define FMOD_ALIGNPOINTER(_ptr, _align) ((((FMOD_UINT_NATIVE)(_ptr)) + ((_align) - 1)) & ~((_align) - 1))
#define FMOD_MEMBER_EXISTS(__x, __y) (__x && ((int)(__x->size) >= (((char *)(&__x->__y) - (char *)__x) + sizeof(__x->__y))))

#define FMOD_SWAPENDIAN_WORD(_x)  ((((unsigned short)(_x) & 0xFF00) >>  8) | \
                                   (((unsigned short)(_x) & 0x00FF) <<  8))

#define FMOD_SWAPENDIAN_DWORD(_x) ((((unsigned int)(_x) & 0x000000FF) << 24) | \
                                   (((unsigned int)(_x) & 0x0000FF00) <<  8) | \
                                   (((unsigned int)(_x) & 0x00FF0000) >>  8) | \
                                   (((unsigned int)(_x) & 0xFF000000) >> 24))

#define FMOD_SWAPENDIAN_QWORD(_x) ((((FMOD_UINT64)(_x) & 0x00000000000000FFULL) << 56) | \
                                   (((FMOD_UINT64)(_x) & 0x000000000000FF00ULL) << 40) | \
                                   (((FMOD_UINT64)(_x) & 0x0000000000FF0000ULL) << 24) | \
                                   (((FMOD_UINT64)(_x) & 0x00000000FF000000ULL) <<  8) | \
                                   (((FMOD_UINT64)(_x) & 0x000000FF00000000ULL) >>  8) | \
                                   (((FMOD_UINT64)(_x) & 0x0000FF0000000000ULL) >> 24) | \
                                   (((FMOD_UINT64)(_x) & 0x00FF000000000000ULL) >> 40) | \
                                   (((FMOD_UINT64)(_x) & 0xFF00000000000000ULL) >> 56))

#define FMOD_SWAPENDIAN_FLOAT(_x) { unsigned int *__tmp = (unsigned int *)&(_x); *__tmp = FMOD_SWAPENDIAN_DWORD(*__tmp); }

#define FMOD_ENCRYPT(x, y) { unsigned char __tmp = (x) ^ (y); \
                             (x) = 0; \
                             (x) |= (__tmp & 0x01) << 7; \
                             (x) |= (__tmp & 0x02) << 5; \
                             (x) |= (__tmp & 0x04) << 3; \
                             (x) |= (__tmp & 0x08) << 1; \
                             (x) |= (__tmp & 0x10) >> 1; \
                             (x) |= (__tmp & 0x20) >> 3; \
                             (x) |= (__tmp & 0x40) >> 5; \
                             (x) |= (__tmp & 0x80) >> 7; }

#define FMOD_DECRYPT(x, y) { unsigned char __tmp = (x); \
                             (x) = 0; \
                             (x) |= (__tmp & 0x01) << 7; \
                             (x) |= (__tmp & 0x02) << 5; \
                             (x) |= (__tmp & 0x04) << 3; \
                             (x) |= (__tmp & 0x08) << 1; \
                             (x) |= (__tmp & 0x10) >> 1; \
                             (x) |= (__tmp & 0x20) >> 3; \
                             (x) |= (__tmp & 0x40) >> 5; \
                             (x) |= (__tmp & 0x80) >> 7; \
                             (x) ^= (y); }

/* Simply reverses the bits the xor's it with the input. */
#define FMOD_ENCRYPT_OLD(x, y) { unsigned char __tmp = (x); \
                             (x) = 0; \
                             (x) |= (__tmp & 0x01) << 7; \
                             (x) |= (__tmp & 0x02) << 5; \
                             (x) |= (__tmp & 0x04) << 3; \
                             (x) |= (__tmp & 0x08) << 1; \
                             (x) |= (__tmp & 0x10) >> 1; \
                             (x) |= (__tmp & 0x20) >> 3; \
                             (x) |= (__tmp & 0x40) >> 5; \
                             (x) |= (__tmp & 0x80) >> 7; \
                             (x) ^= (y); }

#define FMOD_DECRYPT_OLD(x, y) { unsigned char __tmp = (x) ^ (y); \
                             (x) = 0; \
                             (x) |= (__tmp & 0x01) << 7; \
                             (x) |= (__tmp & 0x02) << 5; \
                             (x) |= (__tmp & 0x04) << 3; \
                             (x) |= (__tmp & 0x08) << 1; \
                             (x) |= (__tmp & 0x10) >> 1; \
                             (x) |= (__tmp & 0x20) >> 3; \
                             (x) |= (__tmp & 0x40) >> 5; \
                             (x) |= (__tmp & 0x80) >> 7; }

#endif /* _FMOD_TYPES_H */
