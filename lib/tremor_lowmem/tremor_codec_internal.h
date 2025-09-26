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

 function: libvorbis codec headers

 ********************************************************************/

#ifndef _TREMOR_V_CODECI_H_
#define _TREMOR_V_CODECI_H_

#define CHUNKSIZE 1024

#include "tremor_codebook.h"
#include "tremor_codec.h"

#define VI_TRANSFORMB 1
#define VI_WINDOWB 1
#define VI_TIMEB 1
#define VI_FLOORB 2
#define VI_RESB 3
#define VI_MAPB 1

typedef void fmod_tremor_info_floor;

/* fmod_tremor_dsp_state buffers the current vorbis audio
   analysis/synthesis state.  The DSP state belongs to a specific
   logical bitstream ****************************************************/
struct fmod_tremor_dsp_state{
  fmod_tremor_info *vi;
  
  float **pcm;
  float **mdctright;
  int out_begin;
  int out_end;
  
  int centerW;

  long lW;
  long W;

  ogg_int64_t granulepos;
  ogg_int64_t sequence;
  ogg_int64_t sample_count;
};

//typedef struct fmod_tremor_dsp_state fmod_tremor_dsp_state;

/* Floor backend generic *****************************************/

extern fmod_tremor_info_floor *fmod_tremor_floor1_info_unpack(fmod_tremor_info *,fmod_tremor_buffer *);
extern int fmod_tremor_floor1_info_mem_needed(fmod_tremor_info *,fmod_tremor_buffer *);
extern void fmod_tremor_floor1_free_info(fmod_tremor_info_floor *);
extern int fmod_tremor_floor1_memosize(fmod_tremor_info_floor *);
extern ogg_int32_t *fmod_tremor_floor1_inverse1(struct fmod_tremor_dsp_state *,fmod_tremor_buffer* pb,
                    fmod_tremor_info_floor *,ogg_int32_t *);
extern int fmod_tremor_floor1_inverse2(struct fmod_tremor_dsp_state *,fmod_tremor_info_floor *,
                ogg_int32_t *buffer,float *);


typedef struct{
  char  class_dim;        /* 1 to 8 */
  char  class_subs;       /* 0,1,2,3 (bits: 1<<n poss) */
  unsigned char  class_book;       /* subs ^ dim entries */
  unsigned char  class_subbook[8]; /* [VIF_CLASS][subs] */
} floor1class;

typedef struct{
  floor1class  *fclass;          /* [VIF_CLASS] */
  char         *partitionclass; /* [VIF_PARTS]; 0 to 15 */
  ogg_uint16_t *postlist;       /* [VIF_POSIT+2]; first two implicit */
  char         *forward_index;  /* [VIF_POSIT+2]; */
  char         *hineighbor;     /* [VIF_POSIT]; */
  char         *loneighbor;     /* [VIF_POSIT]; */

  int          partitions;    /* 0 to 31 */
  int          posts;
  int          mult;          /* 1 2 3 or 4 */
} fmod_tremor_info_floor1;

/* Residue backend generic *****************************************/

typedef struct fmod_tremor_info_residue{
  int type;
  unsigned char *stagemasks;
  unsigned char *stagebooks;

/* block-partitioned VQ coded straight residue */
  long begin;
  long end;

  /* first stage (lossless partitioning) */
  int           grouping;         /* group n vectors per partition */
  char          partitions;       /* possible codebooks for a partition */
  unsigned char groupbook;        /* huffbook for partitioning */
  char          stages;
} fmod_tremor_info_residue;

extern void fmod_tremor_res_clear_info(fmod_tremor_info_residue *info);
extern int fmod_tremor_res_unpack(fmod_tremor_info_residue *info,
              fmod_tremor_info *vi,fmod_tremor_buffer *opb);
extern int fmod_tremor_res_mem_needed(fmod_tremor_info *vi,fmod_tremor_buffer *opb);
extern int fmod_tremor_res_inverse(fmod_tremor_dsp_state *, fmod_tremor_buffer* pb,fmod_tremor_info_residue *info,
               float **in,int *nonzero,int ch);

/* mode ************************************************************/
typedef struct {
  unsigned char blockflag;
  unsigned char mapping;
} fmod_tremor_info_mode;

/* Mapping backend generic *****************************************/
typedef struct coupling_step{
  unsigned char mag;
  unsigned char ang;
} coupling_step;

typedef struct submap{
  char floor;
  char residue;
} submap;

typedef struct fmod_tremor_info_mapping{
  int            submaps;

  unsigned char *chmuxlist;
  submap        *submaplist;

  int            coupling_steps;
  coupling_step *coupling;
} fmod_tremor_info_mapping;

extern int fmod_tremor_mapping_info_unpack(fmod_tremor_info_mapping *,fmod_tremor_info *,
                   fmod_tremor_buffer *);
extern int fmod_tremor_mapping_info_mem_needed(fmod_tremor_info *, fmod_tremor_buffer *);
extern void fmod_tremor_mapping_clear_info(fmod_tremor_info_mapping *);
extern int fmod_tremor_mapping_inverse(struct fmod_tremor_dsp_state *, fmod_tremor_buffer* ,fmod_tremor_info_mapping *);

/* fmod_tremor_codec_setup_info contains all the setup information specific to the
   specific compression/decompression mode in progress (eg,
   psychoacoustic settings, channel setup, options, fmod_tremor_codebook
   etc).
*********************************************************************/

typedef struct fmod_tremor_codec_setup_info {
  /* Vorbis supports only short and long blocks, but allows the
     encoder to choose the sizes */

  long blocksizes[2];

  /* modes are the primary means of supporting on-the-fly different
     blocksizes, different channel mappings (LR or M/A),
     different residue backends, etc.  Each mode consists of a
     blocksize flag and a mapping (along with the mapping setup */

  int        modes;
  int        maps;
  int        floors;
  int        residues;
  int        books;

  fmod_tremor_info_mode       *mode_param;
  fmod_tremor_info_mapping    *map_param;
  char                   *floor_type;
  fmod_tremor_info_floor     **floor_param;
  fmod_tremor_info_residue    *residue_param;
  fmod_tremor_codebook               *book_param;
} fmod_tremor_codec_setup_info;

extern fmod_tremor_dsp_state *fmod_tremor_dsp_create(fmod_tremor_info *vi);
extern void     fmod_tremor_dsp_destroy(fmod_tremor_dsp_state *v);

extern int      fmod_tremor_dsp_restart(fmod_tremor_dsp_state *v);
extern int      fmod_tremor_dsp_synthesis(fmod_tremor_dsp_state *vd, fmod_tremor_buffer* pb, int decodep);
extern int      fmod_tremor_dsp_pcmout(fmod_tremor_dsp_state *v,
                  ogg_int16_t *pcm,int samples);
extern int      fmod_tremor_dsp_read(fmod_tremor_dsp_state *v,int samples);
extern long     fmod_tremor_packet_blocksize(fmod_tremor_info *vi,fmod_tremor_buffer *opb);

extern int		fmod_tremor_unpack_books(fmod_tremor_info *vi,fmod_tremor_buffer *opb);
extern int		fmod_tremor_unpack_books_mem_needed(fmod_tremor_info *vi,fmod_tremor_buffer *opb);

#endif
