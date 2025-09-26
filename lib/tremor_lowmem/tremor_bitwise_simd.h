/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
 *                                                                  *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2003    *
 * BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
 *                                                                  *
 ********************************************************************

 function: subsumed libogg includes

 ********************************************************************/
#ifndef _TREMOR_BITWISE_SIMD_H_
#define _TREMOR_BITWISE_SIMD_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "tremor_os_types.h"
#include "fmod_simd_util.h"
    
typedef struct fmod_tremor_buffer
{
    fmod_simd      head;                                             // contains the front bits of the buffer

    // align all these for fast read/write
    int                     bitsremaining     __attribute__ ((aligned (16))); // number of valid bits in head
    const unsigned char*    next              __attribute__ ((aligned (16))); // pointer to next bytes of buffer, incremented 16 bytes at a time
    int                     nextoffset        __attribute__ ((aligned (16))); // 0 or 1, if the next bytes are offset 8bytes from next
    int                     headend           __attribute__ ((aligned (16))); // remaining bytes in buffer
} fmod_tremor_buffer;


extern void  fmod_tremor_buffer_init(fmod_tremor_buffer* b, const unsigned char* data, long length);
extern long  fmod_tremor_buffer_look(fmod_tremor_buffer *b,int bits);
extern long  fmod_tremor_buffer_look_atmost(fmod_tremor_buffer *b,int bits);
extern void  fmod_tremor_buffer_adv(fmod_tremor_buffer *b,int bits);
extern long  fmod_tremor_buffer_read(fmod_tremor_buffer *b,int bits);
extern int   fmod_tremor_buffer_eop(fmod_tremor_buffer *b);

#ifdef __cplusplus
}
#endif

#endif  /* _TREMOR_BITWISE_SIMD_H_ */
