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

 function: maintain the info structure, info <-> header packets

 ********************************************************************/

/* general handling of the header and the tremor_info structure (and
   substructures) */

#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tremor_ogg.h"
#include "tremor_codec.h"
#include "tremor_codec_internal.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"
#include "tremor_os.h"

/* blocksize 0 is guaranteed to be short, 1 is guarantted to be long.
   They may be equal, but short will never ge greater than long */
int fmod_tremor_info_blocksize(fmod_tremor_info *vi,int zo){
  fmod_tremor_codec_setup_info *ci = (fmod_tremor_codec_setup_info *)vi->codec_setup;
  return ci ? ci->blocksizes[zo] : -1;
}



/* Header packing/unpacking ********************************************/


/* all of the real encoding details are here.  The modes, books,
   everything */
int fmod_tremor_unpack_books(fmod_tremor_info *vi,fmod_tremor_buffer *opb){
  fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
  int i;
  if(!ci)return(OV_EFAULT);

  /* fmod_tremor_codebooks */
  ci->books=fmod_tremor_buffer_read(opb,8)+1;
  ci->book_param=(fmod_tremor_codebook *)_fmod_tremor_memalign(16, ci->books*sizeof(*ci->book_param));
  for(i=0;i<ci->books;i++)
    if(fmod_tremor_book_unpack(opb,ci->book_param+i))goto err_out;

  /* time backend settings, not actually used */
  i=fmod_tremor_buffer_read(opb,6);
  for(;i>=0;i--)
    if(fmod_tremor_buffer_read(opb,16)!=0)goto err_out;

  /* floor backend settings */
  ci->floors=fmod_tremor_buffer_read(opb,6)+1;
  ci->floor_param=_fmod_tremor_malloc(sizeof(*ci->floor_param)*ci->floors);
  ci->floor_type=_fmod_tremor_malloc(sizeof(*ci->floor_type)*ci->floors);
  for(i=0;i<ci->floors;i++){
    ci->floor_type[i]=(char)fmod_tremor_buffer_read(opb,16);
    if(ci->floor_type[i]<0 || ci->floor_type[i]>=VI_FLOORB)goto err_out;
    if(ci->floor_type[i])
      ci->floor_param[i]=fmod_tremor_floor1_info_unpack(vi,opb);
    if(!ci->floor_param[i])goto err_out;
  }

  /* residue backend settings */
  ci->residues=fmod_tremor_buffer_read(opb,6)+1;
  ci->residue_param=_fmod_tremor_malloc(sizeof(*ci->residue_param)*ci->residues);
  for(i=0;i<ci->residues;i++)
    if(fmod_tremor_res_unpack(ci->residue_param+i,vi,opb))goto err_out;

  /* residue backend settings */
  ci->maps=fmod_tremor_buffer_read(opb,6)+1;
  ci->map_param=_fmod_tremor_malloc(sizeof(*ci->map_param)*ci->maps);
  for(i=0;i<ci->maps;i++){
    if(fmod_tremor_buffer_read(opb,16)!=0)goto err_out;
    if(fmod_tremor_mapping_info_unpack(ci->map_param+i,vi,opb))goto err_out;
  }
  
  /* mode settings */
  ci->modes=fmod_tremor_buffer_read(opb,6)+1;
  ci->mode_param=
    (fmod_tremor_info_mode *)_fmod_tremor_malloc(ci->modes*sizeof(*ci->mode_param));
  for(i=0;i<ci->modes;i++){
    ci->mode_param[i].blockflag=(unsigned char)fmod_tremor_buffer_read(opb,1);
    if(fmod_tremor_buffer_read(opb,16))goto err_out;
    if(fmod_tremor_buffer_read(opb,16))goto err_out;
    ci->mode_param[i].mapping=(unsigned char)fmod_tremor_buffer_read(opb,8);
    if(ci->mode_param[i].mapping>=ci->maps)goto err_out;
  }
  
  if(fmod_tremor_buffer_read(opb,1)!=1)goto err_out; /* top level EOP check */

  return(0);
 err_out:
  return(OV_EBADHEADER);
}

int fmod_tremor_unpack_books_mem_needed(fmod_tremor_info *vi,fmod_tremor_buffer *opb){
  int i;
  int mem_needed = 0;
  int books;
  int floors;
  int residues;
  int maps;
  int modes;

  /* fmod_tremor_codebooks */
  books=fmod_tremor_buffer_read(opb,8)+1;
  mem_needed += books * sizeof(fmod_tremor_codebook);
  for(i=0;i<books;i++)
  {
    int book_mem = -1;
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 16);
    book_mem = fmod_tremor_book_mem_needed(opb);
    if (book_mem < 0) return -1;
    mem_needed += book_mem;
  }
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);

  /* time backend settings, not actually used */
  i=fmod_tremor_buffer_read(opb,6);
  for(;i>=0;i--)
    fmod_tremor_buffer_adv(opb,16);

  /* floor backend settings */
  floors=fmod_tremor_buffer_read(opb,6)+1;
  mem_needed += sizeof(fmod_tremor_info_floor*)*floors;
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  mem_needed += (sizeof(char)*floors);
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  for(i=0;i<floors;i++){
    int floor_type=fmod_tremor_buffer_read(opb,16);
    int floor_mem = fmod_tremor_floor1_info_mem_needed(vi,opb);
    if (floor_mem < 0) return -1;
    mem_needed += FMOD_ALIGNPOINTER(floor_mem, 4);
  }

  /* residue backend settings */
  residues=fmod_tremor_buffer_read(opb,6)+1;
  mem_needed += sizeof(fmod_tremor_info_residue)*residues;
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  for(i=0;i<residues;i++)
  {
    int res_mem = fmod_tremor_res_mem_needed(vi,opb);
    if (res_mem < 0) return -1;
    mem_needed += res_mem;
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  }

  /* map backend settings */
  maps=fmod_tremor_buffer_read(opb,6)+1;
  mem_needed += sizeof(fmod_tremor_info_mapping)*maps;
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  for(i=0;i<maps;i++){
    fmod_tremor_buffer_adv(opb,16);
    mem_needed += fmod_tremor_mapping_info_mem_needed(vi,opb);
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  }
  
  /* mode settings */
  modes=fmod_tremor_buffer_read(opb,6)+1;
  mem_needed += (modes*sizeof(fmod_tremor_info_mode));
  mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
  for(i=0;i<modes;i++){
    fmod_tremor_buffer_adv(opb,1);
    fmod_tremor_buffer_adv(opb,16);
    fmod_tremor_buffer_adv(opb,16);
    fmod_tremor_buffer_adv(opb,8);
  }
  
  /*if(fmod_tremor_buffer_read(opb,1)!=1)goto err_out;*/

  return mem_needed;
}

#endif