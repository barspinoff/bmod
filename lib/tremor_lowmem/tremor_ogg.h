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
#ifndef _TREMOR_OGG_H
#define _TREMOR_OGG_H

#include <fmod_settings.h>

#if defined(FMOD_VORBIS_OPTIMISATIONS)
#include "tremor_bitwise_simd.h"
#else

#ifdef __cplusplus
extern "C" {
#endif

#include "tremor_os_types.h"


typedef struct fmod_tremor_buffer {
  int            headbit;
  unsigned char *headptr;
  long           headend;
} fmod_tremor_buffer;

extern void  fmod_tremor_buffer_init(fmod_tremor_buffer* b, const unsigned char* data, long length);
extern long  fmod_tremor_buffer_look(fmod_tremor_buffer *b,int bits);
extern void  fmod_tremor_buffer_adv(fmod_tremor_buffer *b,int bits);
extern long  fmod_tremor_buffer_read(fmod_tremor_buffer *b,int bits);
extern int   fmod_tremor_buffer_eop(fmod_tremor_buffer *b);

#ifdef __cplusplus
}
#endif

#endif

#endif  /* _TREMOR_OGG_H */
