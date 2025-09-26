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

function: floor backend 1 implementation

********************************************************************/

#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tremor_ogg.h"
#include "tremor_codec.h"
#include "tremor_codec_internal.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"

extern const float FLOOR_fromdB_LOOKUP[];
#define floor1_rangedB 140 /* floor 1 fixed at -140dB to 0dB range */
#define VIF_POSIT 63

/***********************************************/

static int ilog(unsigned int v)
{
    int ret=0;
    while(v)
    {
        ret++;
        v>>=1;
    }
    return(ret);
}

static void floor1_mergesort(char *index,ogg_uint16_t *vals,ogg_uint16_t n)
{
    ogg_uint16_t i,j;
    char *temp,*A=index,*B=(char*)alloca(n*sizeof(*B));

    for(i=1;i<n;i<<=1)
    {
        for(j=0;j+i<n;)
        {
            int k1=j;
            int mid=j+i;
            int k2=mid;
            int end=(j+i*2<n?j+i*2:n);
            while(k1<mid && k2<end)
            {
                if(vals[A[k1]]<vals[A[k2]])
                    B[j++]=A[k1++];
                else
                    B[j++]=A[k2++];
            }
            while(k1<mid) B[j++]=A[k1++];
            while(k2<end) B[j++]=A[k2++];
        }
        for(;j<n;j++)B[j]=A[j];
        temp=A;A=B;B=temp;
    }

    if(B==index)
    {
        for(j=0;j<n;j++)B[j]=A[j];
    }
}

fmod_tremor_info_floor *fmod_tremor_floor1_info_unpack (fmod_tremor_info *vi,fmod_tremor_buffer *opb)
{
    fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    int j,k,count=0,maxclass=-1,rangebits;

    fmod_tremor_info_floor1 *info=(fmod_tremor_info_floor1 *)_fmod_tremor_calloc(1,sizeof(*info));
    /* read partitions */
    info->partitions=fmod_tremor_buffer_read(opb,5); /* only 0 to 31 legal */
    info->partitionclass=
        (char *)_fmod_tremor_malloc(info->partitions*sizeof(*info->partitionclass));
    for(j=0;j<info->partitions;j++)
    {
        info->partitionclass[j]=(char)fmod_tremor_buffer_read(opb,4); /* only 0 to 15 legal */
        if(maxclass<info->partitionclass[j])maxclass=info->partitionclass[j];
    }

    /* read partition classes */
    info->fclass=
        (floor1class *)_fmod_tremor_malloc((maxclass+1)*sizeof(*info->fclass));
    for(j=0;j<maxclass+1;j++)
    {
        info->fclass[j].class_dim=(char)fmod_tremor_buffer_read(opb,3)+1; /* 1 to 8 */
        info->fclass[j].class_subs=(char)fmod_tremor_buffer_read(opb,2); /* 0,1,2,3 bits */
        if(fmod_tremor_buffer_eop(opb)<0) goto err_out;
        if(info->fclass[j].class_subs)
            info->fclass[j].class_book=(unsigned char)fmod_tremor_buffer_read(opb,8);
        else
            info->fclass[j].class_book=0;
        if(info->fclass[j].class_book>=ci->books)goto err_out;
        for(k=0;k<(1<<info->fclass[j].class_subs);k++)
        {
            info->fclass[j].class_subbook[k]=(unsigned char)(fmod_tremor_buffer_read(opb,8)-1);
            if(info->fclass[j].class_subbook[k]>=ci->books &&
                info->fclass[j].class_subbook[k]!=0xff)goto err_out;
        }
    }

    /* read the post list */
    info->mult=fmod_tremor_buffer_read(opb,2)+1;     /* only 1,2,3,4 legal now */
    rangebits=fmod_tremor_buffer_read(opb,4);

    for(j=0,k=0;j<info->partitions;j++)
        count+=info->fclass[info->partitionclass[j]].class_dim;
    info->postlist=
        (ogg_uint16_t *)_fmod_tremor_malloc((count+2)*sizeof(*info->postlist));
    info->forward_index=
        (char *)_fmod_tremor_malloc((count+2)*sizeof(*info->forward_index));
    info->loneighbor=
        (char *)_fmod_tremor_malloc(count*sizeof(*info->loneighbor));
    info->hineighbor=
        (char *)_fmod_tremor_malloc(count*sizeof(*info->hineighbor));

    count=0;
    for(j=0,k=0;j<info->partitions;j++)
    {
        count+=info->fclass[info->partitionclass[j]].class_dim;
        for(;k<count;k++)
        {
            int t=info->postlist[k+2]=(ogg_uint16_t)fmod_tremor_buffer_read(opb,rangebits);
            if(t>=(1<<rangebits))goto err_out;
        }
    }
    if(fmod_tremor_buffer_eop(opb))goto err_out;
    info->postlist[0]=0;
    info->postlist[1]=1<<rangebits;
    info->posts=count+2;

    /* also store a sorted position index */
    for(j=0;j<info->posts;j++)info->forward_index[j]=j;
    floor1_mergesort(info->forward_index,info->postlist,info->posts);

    /* discover our neighbors for decode where we don't use fit flags
    (that would push the neighbors outward) */
    for(j=0;j<info->posts-2;j++)
    {
        int lo=0;
        int hi=1;
        int lx=0;
        int hx=info->postlist[1];
        int currentx=info->postlist[j+2];
        for(k=0;k<j+2;k++)
        {
            int x=info->postlist[k];
            if(x>lx && x<currentx)
            {
                lo=k;
                lx=x;
            }
            if(x<hx && x>currentx)
            {
                hi=k;
                hx=x;
            }
        }
        info->loneighbor[j]=lo;
        info->hineighbor[j]=hi;
    }

    return(info);

err_out:
    return(NULL);
}

int fmod_tremor_floor1_info_mem_needed (fmod_tremor_info *vi,fmod_tremor_buffer *opb)
{
    fmod_tremor_codec_setup_info     *ci=(fmod_tremor_codec_setup_info *)vi->codec_setup;
    int j,k,count=0,maxclass=-1,rangebits;
    int mem_needed=0;
    int partitions;
    char* partitionclass;
    char* classdims;
    int class_subs;

    mem_needed += sizeof(fmod_tremor_info_floor1);
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    /* read partitions */
    partitions=fmod_tremor_buffer_read(opb,5); /* only 0 to 31 legal */
    mem_needed += (partitions*sizeof(char));
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    partitionclass = (char*) alloca(sizeof(char)*partitions);
    for(j=0;j<partitions;j++)
    {
        partitionclass[j]=(char)fmod_tremor_buffer_read(opb,4); /* only 0 to 15 legal */
        if(maxclass<partitionclass[j])maxclass=partitionclass[j];
    }

    /* read partition classes */
    mem_needed += ((maxclass+1)*sizeof(floor1class));
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    classdims = (char*) alloca(sizeof(char)*(maxclass+1));
    for(j=0;j<maxclass+1;j++)
    {
        classdims[j]=(char)fmod_tremor_buffer_read(opb,3)+1; /* 1 to 8 */
        class_subs=fmod_tremor_buffer_read(opb,2); /* 0,1,2,3 bits */
        if(class_subs)
        {
            fmod_tremor_buffer_adv(opb,8);
        }
        for(k=0;k<(1<<class_subs);k++)
        {
            fmod_tremor_buffer_adv(opb,8);
        }
    }

    /* read the post list */
    fmod_tremor_buffer_adv(opb,2);
    rangebits=fmod_tremor_buffer_read(opb,4);

    for(j=0,k=0;j<partitions;j++)
    {
        count+=classdims[partitionclass[j]];
    }
    mem_needed += ((count+2)*sizeof(ogg_uint16_t));    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    mem_needed += ((count+2)*sizeof(char));    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    mem_needed += (count*sizeof(char));    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    mem_needed += (count*sizeof(char));    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);

    count=0;
    for(j=0,k=0;j<partitions;j++)
    {
        count+=classdims[partitionclass[j]];
        for(;k<count;k++)
        {
            fmod_tremor_buffer_adv(opb,rangebits);
        }
    }

    if(fmod_tremor_buffer_eop(opb)) return -1;

    return mem_needed;
}

static int render_point(int x0,int x1,int y0,int y1,int x)
{
    y0&=0x7fff; /* mask off flag */
    y1&=0x7fff;

    {
        int dy=y1-y0;
        int adx=x1-x0;
        int ady=abs(dy);
        int err=ady*(x-x0);

        int off=err/adx;
        if(dy<0)return(y0-off);
        return(y0+off);
    }
}

int fmod_tremor_floor1_memosize(fmod_tremor_info_floor *i)
{
    fmod_tremor_info_floor1 *info=(fmod_tremor_info_floor1 *)i;
    return info->posts;
}

static int quant_look[4]={256,128,86,64};

ogg_int32_t *fmod_tremor_floor1_inverse1(fmod_tremor_dsp_state *vd, fmod_tremor_buffer* pb, fmod_tremor_info_floor *in, ogg_int32_t *fit_value)
{
    fmod_tremor_info_floor1 *info=(fmod_tremor_info_floor1 *)in;
    fmod_tremor_codec_setup_info   *ci=(fmod_tremor_codec_setup_info *)vd->vi->codec_setup;

    int i,j,k;
    fmod_tremor_codebook *books=ci->book_param;
    int quant_q=quant_look[info->mult-1];

    /* unpack wrapped/predicted values from stream */
    if(fmod_tremor_buffer_read(pb,1)==1)
    {
        fit_value[0]=fmod_tremor_buffer_read(pb,ilog(quant_q-1));
        fit_value[1]=fmod_tremor_buffer_read(pb,ilog(quant_q-1));

        /* partition by partition */
        for(i=0,j=2;i<info->partitions;i++)
        {
            int classv=info->partitionclass[i];
            int cdim=info->fclass[classv].class_dim;
            int csubbits=info->fclass[classv].class_subs;
            int csub=1<<csubbits;
            int cval=0;

            /* decode the partition's first stage cascade value */
            if(csubbits)
            {
                cval=fmod_tremor_book_decode(books+info->fclass[classv].class_book,pb);

                if(cval==-1)goto eop;
            }

            for(k=0;k<cdim;k++)
            {
                int book=info->fclass[classv].class_subbook[cval&(csub-1)];
                cval>>=csubbits;
                if(book!=0xff)
                {
                    if((fit_value[j+k]=fmod_tremor_book_decode(books+book,pb))==-1)
                        goto eop;
                }
                else
                {
                    fit_value[j+k]=0;
                }
            }
            j+=cdim;
        }

        /* unwrap positive values and reconsitute via linear interpolation */
        for(i=2;i<info->posts;i++)
        {
            int predicted=render_point(info->postlist[info->loneighbor[i-2]],
                info->postlist[info->hineighbor[i-2]],
                fit_value[info->loneighbor[i-2]],
                fit_value[info->hineighbor[i-2]],
                info->postlist[i]);
            int hiroom=quant_q-predicted;
            int loroom=predicted;
            int room=(hiroom<loroom?hiroom:loroom)<<1;
            int val=fit_value[i];

            if(val)
            {
                if(val>=room)
                {
                    if(hiroom>loroom)
                    {
                        val = val-loroom;
                    }
                    else
                    {
                        val = -1-(val-hiroom);
                    }
                }
                else
                {
                    if(val&1)
                    {
                        val= -((val+1)>>1);
                    }
                    else
                    {
                        val>>=1;
                    }
                }

                fit_value[i]=val+predicted;
                fit_value[info->loneighbor[i-2]]&=0x7fff;
                fit_value[info->hineighbor[i-2]]&=0x7fff;
            }
            else
            {
                fit_value[i]=predicted|0x8000;
            }
        }

        return(fit_value);
    }
eop:
    return(NULL);
}

static void render_line(int n, int x0,int x1,int y0,int y1,float *d)
{
    int dy=y1-y0;
    int adx=x1-x0;
    int ady=abs(dy);
    int base=dy/adx;
    int sy=(dy<0?base-1:base+1);
    int x=x0;
    int y=y0;
    int err=0;

    ady-=abs(base*adx);

    if(n>x1)
    {
        n=x1;
    }

    if(x<n)
    {
        d[x]*=FLOOR_fromdB_LOOKUP[y];
    }

    while(++x<n)
    {
        err=err+ady;
        if(err>=adx)
        {
            err-=adx;
            y+=sy;
        }
        else
        {
            y+=base;
        }
        d[x]*=FLOOR_fromdB_LOOKUP[y];
    }
}

int fmod_tremor_floor1_inverse2(fmod_tremor_dsp_state *vd, fmod_tremor_info_floor *in, ogg_int32_t *fit_value, float *out)
{
    fmod_tremor_info_floor1 *info = (fmod_tremor_info_floor1 *)in;

    fmod_tremor_codec_setup_info *ci = (fmod_tremor_codec_setup_info *)vd->vi->codec_setup;
    int n = ci->blocksizes[vd->W] / 2;
    int j;

    if(fit_value)
    {
        int hx=0;
        int lx=0;
        int ly=fit_value[0]*info->mult;
        for(j=1;j<info->posts;j++)
        {
            int current=info->forward_index[j];
            int hy=fit_value[current]&0x7fff;
            if(hy==fit_value[current])
            {
                hy*=info->mult;
                hx=info->postlist[current];

                render_line(n,lx,hx,ly,hy,out);

                lx=hx;
                ly=hy;
            }
        }
        for(j=hx;j<n;j++)
        {
                out[j]*=FLOOR_fromdB_LOOKUP[ly]; /* be certain */
        }
        return(1);
    }
    FMOD_memset(out,0,sizeof(*out)*n);
    return(0);
}

#endif