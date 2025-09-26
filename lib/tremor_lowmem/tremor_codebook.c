
/********************************************************************
*                                                                  *
* THIS FILE IS PART OF THE OggVorbis 'TREMOR' CODEC SOURCE CODE.   *
*                                                                  *
* USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
* GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
* IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
*                                                                  *
* THE OggVorbis 'TREMOR' SOURCE CODE IS (C) COPYRIGHT 1994-2002    *
* BY THE Xiph.Org FOUNDATION http://www.xiph.org/                  *
*                                                                  *
********************************************************************

function: basic fmod_tremor_codebook pack/unpack/code/decode operations

********************************************************************/
#include <fmod_settings.h>

#ifdef FMOD_SUPPORT_FSB_VORBIS

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tremor_ogg.h"
#include "tremor_codec.h"
#include "tremor_codebook.h"
#include "tremor_misc.h"
#include "tremor_os.h"
#include <assert.h>


/**** pack/unpack helpers ******************************************/
static int _ilog(unsigned int v)
{
    int ret=0;
    while(v)
    {
        ret++;
        v>>=1;
    }
    return(ret);
}

/* given a list of word lengths, generate a list of codewords.  Works
   for length ordered or unordered, always assigns the lowest valued
   codewords first.  Extended to handle unused entries (length 0) */
static int _make_words(ogg_uint32_t *r, char *l,ogg_int32_t n,ogg_int32_t sparsecount)
{
    ogg_int32_t i,j,count=0;
    ogg_uint32_t marker[33];
    FMOD_memset(marker,0,sizeof(marker));

    for(i=0;i<n;i++)
    {
        ogg_int32_t length=l[i];
        if(length>0)
        {
            ogg_uint32_t entry=marker[length];

            /* when we claim a node for an entry, we also claim the nodes
                below it (pruning off the imagined tree that may have dangled
                from it) as well as blocking the use of any nodes directly
                above for leaves */

            /* update ourself */
            if(length<32 && (entry>>length))
            {
                /* error condition; the lengths must specify an overpopulated tree */
                //_ogg_free(r);
                return(-1);
            }
            r[count++]=entry;

            /* Look to see if the next shorter marker points to the node
                above. if so, update it and repeat.  */
            {
                for(j=length;j>0;j--)
                {
                    if(marker[j]&1)
                    {
                        /* have to jump branches */
                        if(j==1)
                        {
                            marker[1]++;
                        }
                        else
                        {
                            marker[j]=marker[j-1]<<1;
                        }
                        break; /* invariant says next upper marker would already
                                    have been moved if it was on the same path */
                    }
                    marker[j]++;
                }
            }

            /* prune the tree; the implicit invariant says all the longer
                markers were dangling from our just-taken node.  Dangle them
                from our *new* node. */
            for(j=length+1;j<33;j++)
            {
                if((marker[j]>>1) == entry)
                {
                    entry=marker[j];
                    marker[j]=marker[j-1]<<1;
                }
                else
                {
                    break;
                }
            }
        }
        else
        {
            if(sparsecount==0)count++;
        }
    }

    /* sanity check the huffman tree; an underpopulated tree must be
        rejected. The only exception is the one-node pseudo-nil tree,
        which appears to be underpopulated because the tree doesn't
        really exist; there's only one possible 'codeword' or zero bits,
        but the above tree-gen code doesn't mark that. */
    if(sparsecount != 1)
    {
        for(i=1;i<33;i++)
        {
            if(marker[i] & (0xffffffffUL>>(32-i)))
            {
                return(-1);
            }
        }
    }

    /* bitreverse the words because our bitwise packer/unpacker is LSb
        endian */
    for(i=0,count=0;i<n;i++)
    {
        ogg_uint32_t temp=0;
        for(j=0;j<l[i];j++)
        {
            temp<<=1;
            temp|=(r[count]>>j)&1;
        }

        if(sparsecount)
        {
            if(l[i])
            r[count++]=temp;
        }
        else
        {
            r[count++]=temp;
        }
    }

    return(0);
}

static ogg_uint32_t bitreverse(ogg_uint32_t x){
  x=    ((x>>16)&0x0000ffff) | ((x<<16)&0xffff0000);
  x=    ((x>> 8)&0x00ff00ff) | ((x<< 8)&0xff00ff00);
  x=    ((x>> 4)&0x0f0f0f0f) | ((x<< 4)&0xf0f0f0f0);
  x=    ((x>> 2)&0x33333333) | ((x<< 2)&0xcccccccc);
  return((x>> 1)&0x55555555) | ((x<< 1)&0xaaaaaaaa);
}

static int sort32a(const void *a,const void *b){
  return ( **(ogg_uint32_t **)a>**(ogg_uint32_t **)b)-
    ( **(ogg_uint32_t **)a<**(ogg_uint32_t **)b);
}

/* decode fmod_tremor_codebook arrangement is more heavily optimized than encode */
static int _book_init_decode(char* lengthlist, int nqvals, ogg_uint16_t* qvals, fmod_tremor_codebook *c)
{
    int i,j,tabn,n;
    int *sortindex;
    
    if(c->used_entries>0)
    {

        /* two different remappings go on here.

        First, we collapse the likely sparse fmod_tremor_codebook down only to
        actually represented values/words.  This collapsing needs to be
        indexed as map-valueless books are used to encode original entry
        positions as integers.

        Second, we reorder all vectors, including the entry index above,
        by sorted bitreversed codeword to allow treeless decode. */

        /* perform sort */
        ogg_uint32_t *codes=(ogg_uint32_t*)alloca((c->used_entries?c->used_entries:c->entries)*sizeof(ogg_uint32_t));
        int res = _make_words(codes, lengthlist,c->entries,c->used_entries);
        ogg_uint32_t **codep=(ogg_uint32_t **)alloca(sizeof(*codep)*c->used_entries);

        if(res<0)goto err_out;

        for(i=0;i<c->used_entries;i++)
        {
            codes[i]=bitreverse(codes[i]);
            codep[i]=codes+i;
        }

        qsort(codep,c->used_entries,sizeof(*codep),sort32a);

        sortindex=(int*)alloca(c->used_entries*sizeof(*sortindex));

        /* the index is a reverse index */
        for(i=0;i<c->used_entries;i++)
        {
            int position=(int)(codep[i]-codes);
            sortindex[position]=i;
        }
        
        if (c->code_numbytes == 2)
        {
            c->codes=(ogg_uint16_t*)_fmod_tremor_memalign(16, (c->used_entries+1)*sizeof(ogg_uint16_t));
            for(i=0;i<c->used_entries;i++)
            {
                ((ogg_uint16_t*)c->codes)[sortindex[i]]=(codes[i])>>16;
            }
            for(;i<((c->used_entries+1+7)&~7);i++)
            {
                ((ogg_uint16_t*)c->codes)[i]=0xFFFF;
            }
        }
        else
        {
            c->codes=(ogg_uint32_t*)_fmod_tremor_memalign(16, (c->used_entries+1)*sizeof(ogg_uint32_t));
            for(i=0;i<c->used_entries;i++)
            {
                ((ogg_uint32_t*)c->codes)[sortindex[i]]=codes[i];
            }
            for(;i<((c->used_entries+1+3)&~3);i++)
            {
                ((ogg_uint32_t*)c->codes)[i]=0xFFFFFFFF;
            }
        }

        
        if(c->maptype)
        {
            int k, count=0;
            c->values = _fmod_tremor_malloc(c->used_entries * c->value_numbytes);

            /* most of the time, entries%dimensions == 0, but we need to be
                well defined.  We define that the possible vales at each
                scalar is values == entries/dim.  If entries%dim != 0, we'll
                have 'too few' values (values*dim<entries), which means that
                we'll have 'left over' entries; left over entries use zeroed
                values (and are wasted).  So don't generate codebooks like
                that */
            for(j=0;j<c->entries;j++)
            {
                if(lengthlist[j])
                {
                    int indexdiv=1;                    
                    ogg_uint16_t val = 0;
                    for(k=0;k<c->dim;k++)
                    {
                        int index= (j/indexdiv)%nqvals;
                        val|=qvals[index] << (k * c->q_bits);
                        indexdiv*=nqvals;
                    }
                    
                    if (c->value_numbytes == 1)
                    {
                        ((unsigned char*)c->values)[sortindex[count]]=(unsigned char)val;
                    }
                    else
                    {
                        ((ogg_uint16_t*)c->values)[sortindex[count]]=val;
                    }
                    count++;
                }
            }
        }
        else
        {
            c->index=(short*)_fmod_tremor_malloc(c->used_entries*sizeof(ogg_uint16_t));        

            for(n=0,i=0;i<c->entries;i++)
            {
                if(lengthlist[i]>0)
                {
                    c->index[sortindex[n++]]=i;
                }
            }
        }

        c->codelengths=(char*)_fmod_tremor_malloc(c->used_entries*sizeof(char));
        for(n=0,i=0;i<c->entries;i++)
        {
            if(lengthlist[i]>0)
            {
                c->codelengths[sortindex[n++]]=lengthlist[i];
            }
        }

        c->firsttablen=_ilog(c->used_entries)-4; /* this is magic */        
        if(c->firsttablen<5)c->firsttablen=5;
        if(c->firsttablen>8)c->firsttablen=8;

        tabn=1<<c->firsttablen;
        c->firsttable=(ogg_uint16_t*)_fmod_tremor_calloc(tabn,sizeof(*c->firsttable));
        FMOD_memset(c->firsttable, 0, tabn*sizeof(*c->firsttable));

        for(i=0;i<c->used_entries;i++)
        {
            if(c->codelengths[i]<=c->firsttablen)
            {
                
                ogg_uint32_t orig=bitreverse(c->code_numbytes==2?((ogg_uint16_t*)c->codes)[i]<<16:((ogg_uint32_t*)c->codes)[i]);
                
                for(j=0;j<(1<<(c->firsttablen-c->codelengths[i]));j++)
                {
                    c->firsttable[orig|(j<<c->codelengths[i])]=i+1;
                }
            }
        }

        /* now fill in 'unused' entries in the firsttable with hi/lo search
            hints for the non-direct-hits */
        {
            ogg_uint32_t mask=0xfffffffeUL<<(31-c->firsttablen);
            ogg_int32_t lo=0,hi=0;

            for(i=0;i<tabn;i++)
            {
                ogg_uint32_t word=i<<(32-c->firsttablen);
                if(c->firsttable[bitreverse(word)]==0)
                {
                    while((lo+1)<c->used_entries && (c->code_numbytes==2?((ogg_uint16_t*)c->codes)[lo+1]<<16:((ogg_uint32_t*)c->codes)[lo+1])<=word)lo++;
                    //while(    hi<c->used_entries && word>=((c->code_numbytes==2?((ogg_uint16_t*)c->codes)[hi]<<16:((ogg_uint32_t*)c->codes)[hi])&mask))hi++;

                    /* we only actually have 15 bits per hint to play with here.
                        In order to overflow gracefully (nothing breaks, efficiency
                        just drops), encode as the difference from the extremes. */
                    {
                        ogg_uint32_t loval=lo;
                        //ogg_uint32_t hival=c->used_entries-hi;

                        if(loval>0x7fff)loval=0x7fff;
                        //if(hival>0x7fff)hival=0x7fff;
                        //c->firsttable[bitreverse(word)]=
                        //    0x80000000UL | (loval<<15) | hival;
                        c->firsttable[bitreverse(word)]= (ogg_uint16_t)(0x8000 | loval);
                    }
                }
            }
        }
    }

    return(0);
err_out:
    return(-1);
}


#define VQ_FEXP 10
#define VQ_FMAN 21
#define VQ_FEXP_BIAS 768 /* bias toward values smaller than 1. */

static float _float32_unpack(ogg_int32_t val)
{
  double mant=val&0x1fffff;
  int    sign=val&0x80000000;
  ogg_int32_t   exp =(val&0x7fe00000L)>>VQ_FMAN;
  if(sign)mant= -mant;
  return((float)ldexp(mant,exp-(VQ_FMAN-1)-VQ_FEXP_BIAS));
}



/* most of the time, entries%dimensions == 0, but we need to be
well defined.  We define that the possible vales at each
scalar is values == entries/dim.  If entries%dim != 0, we'll
have 'too few' values (values*dim<entries), which means that
we'll have 'left over' entries; left over entries use zeroed
values (and are wasted).  So don't generate codebooks like
that */
/* there might be a straightforward one-line way to do the below
that's portable and totally safe against roundoff, but I haven't
thought of it.  Therefore, we opt on the side of caution */
static long _book_maptype1_quantvals(int entries, int dim)
{
    /* get us a starting hint, we'll polish it below */
    int bits=_ilog(entries);
    int vals=entries>>((bits-1)*(dim-1)/dim);

    while(1)
    {
        long acc=1;
        long acc1=1;
        int i;
        for(i=0;i<dim;i++)
        {
            acc*=vals;
            acc1*=vals+1;
        }
        if(acc<=entries && acc1>entries)
        {
            return(vals);
        }
        else
        {
            if(acc>entries)
            {
                vals--;
            }
            else
            {
                vals++;
            }
        }
    }
}

int fmod_tremor_book_unpack(fmod_tremor_buffer *opb,fmod_tremor_codebook *s)
{
    char         *lengthlist=NULL;
    int           quantvals=0;
    long          i,j;
    int           maptype;
    int           seq=0;
    ogg_uint16_t* qvals=NULL;

    memset(s,0,sizeof(*s));

    /* make sure alignment is correct */
    if(fmod_tremor_buffer_read(opb,24)!=0x564342)goto _eofout;

    /* first the basic parameters */
    s->dim=(char)fmod_tremor_buffer_read(opb,16);
    s->entries=(short)fmod_tremor_buffer_read(opb,24);
    if(s->entries==-1)goto _eofout;

    /* codeword ordering.... length ordered or unordered? */
    switch((int)fmod_tremor_buffer_read(opb,1))
    {
    case 0:
        /* unordered */
        lengthlist=(char *)alloca(sizeof(*lengthlist)*s->entries);

        /* allocated but unused entries? */
        if(fmod_tremor_buffer_read(opb,1))
        {
            /* yes, unused entries */

            for(i=0;i<s->entries;i++)
            {
                if(fmod_tremor_buffer_read(opb,1))
                {
                    long num=fmod_tremor_buffer_read(opb,5);
                    if(num==-1)goto _eofout;
                    lengthlist[i]=(char)(num+1);
                    s->used_entries++;
                    if(num+1>s->codelength_max)s->codelength_max=(char)(num+1);
                }
                else
                {
                    lengthlist[i]=0;
                }
            }
        }
        else
        {
            /* all entries used; no tagging */
            s->used_entries=s->entries;
            for(i=0;i<s->entries;i++)
            {
                long num=fmod_tremor_buffer_read(opb,5);
                if(num==-1)goto _eofout;
                lengthlist[i]=(char)(num+1);
                if(num+1>s->codelength_max)s->codelength_max=(char)(num+1);
            }
        }

        break;
    case 1:
        /* ordered */
        {
            long length=fmod_tremor_buffer_read(opb,5)+1;

            s->used_entries=s->entries;
            lengthlist=(char *)alloca(sizeof(*lengthlist)*s->entries);

            for(i=0;i<s->entries;)
            {
                long num=fmod_tremor_buffer_read(opb,_ilog(s->entries-i));
                if(num==-1)goto _eofout;
                for(j=0;j<num && i<s->entries;j++,i++)
                {
                    lengthlist[i]=(char)length;
                }
                s->codelength_max=(char)length;
                length++;
            }
        }
        break;
    default:
        /* EOF */
        goto _eofout;
    }

    /* Do we have a mapping to unpack? */

    if((maptype=fmod_tremor_buffer_read(opb,4))>0)
    {
        long packedmin = fmod_tremor_buffer_read(opb,32);
        long packeddel = fmod_tremor_buffer_read(opb,32);
        s->qmin = _float32_unpack(packedmin);
        s->qdel = _float32_unpack(packeddel);
        s->q_bits=(char)fmod_tremor_buffer_read(opb,4)+1;
        seq=fmod_tremor_buffer_read(opb,1);
    }

    if (seq)
    {
        // Don't support sequence packing
        return -1;
    }
    
    s->maptype = maptype;
    switch(maptype)
    {
    case 0:
        quantvals = 0;
        break;
    case 1:        
        /* mapping type 1; implicit values by lattice  position */
        quantvals=_book_maptype1_quantvals(s->entries, s->dim);
        break;
    case 2:
        /* don't support map type 2 */
        return -1;
    default:
        break;
    }
    
    if (maptype)
    {        
        qvals=(ogg_uint16_t*)alloca(sizeof(ogg_uint16_t)*quantvals);
        for(i=0;i<quantvals;i++)
        {
            ((ogg_uint16_t*)qvals)[i]=(ogg_uint16_t)fmod_tremor_buffer_read(opb,s->q_bits);
        }

        if (s->dim * s->q_bits <= 8)
        {
            s->value_numbytes = 1;
        }
        else if (s->dim * s->q_bits <= 16)
        {
            s->value_numbytes = 2;
        }
        else
        {
            return -1; // only support 1 or 2 bytes per value
        }
    }

    if (s->codelength_max <= 16)
    {
        s->code_numbytes = 2;
    }
    else
    {
        s->code_numbytes = 4;
    }

    _book_init_decode(lengthlist, quantvals, qvals, s);

    if(fmod_tremor_buffer_eop(opb))goto _eofout;

    return 0;
_eofout:
    return -1;
}

int fmod_tremor_book_mem_needed(fmod_tremor_buffer *opb)
{
    char   *lengthlist=NULL;
    int     quantvals=0;
    long    i,j;
    int     maptype;
    int     mem_needed=0;
    int     dim;
    int     entries;
    int     used_entries=0;
    int     q_bits;
    int     codelength_max=0;

    if(fmod_tremor_buffer_read(opb,24)!=0x564342) return -1;

    /* first the basic parameters */
    dim=fmod_tremor_buffer_read(opb,16);
    entries=fmod_tremor_buffer_read(opb,24);
    if(entries==-1) return -1;

    /* codeword ordering.... length ordered or unordered? */
    switch((int)fmod_tremor_buffer_read(opb,1))
    {
    case 0:
        /* unordered */
        lengthlist=(char *)alloca(sizeof(*lengthlist)*entries);

        /* allocated but unused entries? */
        if(fmod_tremor_buffer_read(opb,1))
        {
            /* yes, unused entries */

            for(i=0;i<entries;i++)
            {
                if(fmod_tremor_buffer_read(opb,1))
                {
                    long num=fmod_tremor_buffer_read(opb,5);
                    if(num==-1)return -1;
                    lengthlist[i]=(char)(num+1);
                    used_entries++;
                    if(num+1>codelength_max)codelength_max=num+1;
                }
                else
                {
                    lengthlist[i]=0;
                }
            }
        }
        else
        {
            /* all entries used; no tagging */
            used_entries=entries;
            for(i=0;i<entries;i++)
            {
                long num=fmod_tremor_buffer_read(opb,5);
                if(num==-1)return -1;
                lengthlist[i]=(char)(num+1);
                if(num+1>codelength_max)codelength_max=num+1;
            }
        }

        break;
    case 1:
        /* ordered */
        {
            long length=fmod_tremor_buffer_read(opb,5)+1;
            used_entries=entries;
            lengthlist=(char *)alloca(sizeof(*lengthlist)*entries);
            for(i=0;i<entries;)
            {
                long num=fmod_tremor_buffer_read(opb,_ilog(entries-i));
                if(num==-1)return -1;
                for(j=0;j<num && i<entries;j++,i++)
                {
                    lengthlist[i]=(char)length;
                }
                length++;
                codelength_max=length;
            }
        }
        break;
    default:
        return -1;
    }

    /* Do we have a mapping to unpack? */

    if((maptype=fmod_tremor_buffer_read(opb,4))>0)
    {
        fmod_tremor_buffer_adv(opb,32);
        fmod_tremor_buffer_adv(opb,32);
        q_bits=fmod_tremor_buffer_read(opb,4)+1;
        fmod_tremor_buffer_adv(opb,1);
    }
    
    switch(maptype)
    {
    case 0:
        quantvals = 0;
        break;
    case 1:        
        /* mapping type 1; implicit values by lattice  position */
        quantvals = _book_maptype1_quantvals(entries, dim);
        break;
    case 2:
        /* mapping type 2; explicit array of values */
        quantvals=entries*dim;
        break;
    default:
        break;
    }
        
    if (maptype)
    {        
        for(i=0;i<quantvals;i++)
        {
            fmod_tremor_buffer_adv(opb,q_bits);
        }
    }

    // codes
    if (codelength_max <= 16)
    {
         mem_needed += (used_entries+1)*sizeof(ogg_uint16_t);
    }
    else
    {
         mem_needed += (used_entries+1)*sizeof(ogg_uint32_t);
    }
    
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 16);
    
    // valueslist
    if (maptype)
    {
        if ((q_bits * dim) <= 8)
        {
            mem_needed += used_entries * sizeof(unsigned char);
        }
        else
        {
            mem_needed += used_entries * sizeof(ogg_uint16_t);
        }
    }
    else
    {
        // index
        mem_needed += used_entries * sizeof(short);
    }
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);


    // length list
    mem_needed += used_entries*sizeof(char);
    mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);

    {
        int tabn, firsttablen;
        firsttablen=_ilog(used_entries)-4; /* this is magic */        
        if(firsttablen<5) firsttablen=5;
        if(firsttablen>8) firsttablen=8;

        tabn=1<<firsttablen;
        mem_needed += tabn * sizeof(ogg_uint16_t);
        mem_needed = FMOD_ALIGNPOINTER(mem_needed, 4);
    }

    if(fmod_tremor_buffer_eop(opb)) return -1;

    return mem_needed;
}

static ogg_int32_t decode_packed_entry_number(fmod_tremor_codebook *book, fmod_tremor_buffer *b)
{
    int  read=book->codelength_max;
    ogg_int32_t lo;
    ogg_uint32_t testword;
    ogg_int32_t lok = fmod_tremor_buffer_look(b,book->firsttablen);

    if (lok >= 0) {
        ogg_int32_t entry = book->firsttable[lok];
        if(entry&0x8000)
        {
            lo=(entry)&0x7fff;
        }
        else
        {
            fmod_tremor_buffer_adv(b, book->codelengths[entry-1]);
            return(entry-1);
        }
    }
    else
    {
        lo=0;
    }

    lok = fmod_tremor_buffer_look(b, read);

    while(lok<0 && read>1)
    {
        lok = fmod_tremor_buffer_look(b, --read);
    }
    if(lok<0)return -1;

    /* bisect search for the codeword in the ordered list */
    testword=bitreverse((ogg_uint32_t)lok);
    if (book->code_numbytes == 2)
    {        
        testword >>= 16;
        lo--;
        do
        {
            lo++;       
        } while (lo < book->used_entries && !((unsigned)(((ogg_uint16_t*)book->codes)[lo])>testword));
        lo--;
    }
    else
    {
        lo--;
        do
        {
            lo++;
        }
        while (lo < book->used_entries && !(((ogg_uint32_t*)book->codes)[lo]>testword));
        lo--;
    }

    if(book->codelengths[lo]<=read)
    {
        fmod_tremor_buffer_adv(b, book->codelengths[lo]);
        return(lo);
    }

    fmod_tremor_buffer_adv(b, read);

    return(-1);
}

/* returns the [original, not compacted] entry number or -1 on eof *********/
long fmod_tremor_book_decode(fmod_tremor_codebook *book, fmod_tremor_buffer *b)
{
    if(book->used_entries>0)
    {
        ogg_int32_t packed_entry=decode_packed_entry_number(book,b);
        if(packed_entry>=0)
        {
            return book->index[packed_entry];
        }
    }

    /* if there's no index, the fmod_tremor_codebook unpacking isn't collapsed */
    return(-1);
}


static int decode_map(fmod_tremor_codebook *s, fmod_tremor_buffer *b, float *v)
{
    ogg_uint32_t entry = decode_packed_entry_number(s,b);
    int i=0;
    ogg_uint32_t t=0;
    ogg_int32_t* q;
    if(fmod_tremor_buffer_eop(b))
    {
        return(-1);
    }

    q = (ogg_int32_t*) alloca(sizeof(ogg_int32_t) * s->dim);
        
    if(entry==-1)return(-1);
    
    if (s->value_numbytes == 1)
    {
        t = ((unsigned char*)s->values)[entry];
    }
    else
    {
        t = ((ogg_uint16_t*)s->values)[entry];
    }
    
    {
        int mask=(1<<s->q_bits)-1;
        for(i=0;i<s->dim;i++)
        {
            q[i]=t&mask;
            t>>=s->q_bits;
        }
    }
    

    for(i = 0; i < s->dim; i++)
    {
        v[i]= (float)fabs(q[i]) * s->qdel + s->qmin;
    }
    
    return 0;
}

/* returns 0 on OK or -1 on eof *************************************/

long fmod_tremor_book_decodevs_add(fmod_tremor_codebook *book,float *a, fmod_tremor_buffer *b,int n)
{
    if(book->used_entries>0)
    {
        int step=n/book->dim;
        float *v = (float *)alloca(sizeof(*v)*book->dim);
        int i,j,o;

        for (j=0;j<step;j++)
        {
            if(decode_map(book,b,v))return -1;
            for(i=0,o=j;i<book->dim;i++,o+=step)
                a[o]+=v[i];
        }
    }
    return 0;
}

long fmod_tremor_book_decodev_add(fmod_tremor_codebook *book,float *a,fmod_tremor_buffer *b,int n)
{
    if(book->used_entries>0)
    {
        float *v = (float *)alloca(sizeof(*v)*book->dim);
        int i,j;

        for(i=0;i<n;)
        {
            if(decode_map(book,b,v))return -1;
            for (j=0;j<book->dim;j++)
                a[i++]+=v[j];
        }
    }
    return 0;
}

long fmod_tremor_book_decodev_set(fmod_tremor_codebook *book,float *a, fmod_tremor_buffer *b,int n)
{
    if(book->used_entries>0)
    {
        float *v = (float *)alloca(sizeof(*v)*book->dim);
        int i,j;

        for(i=0;i<n;)
        {
            if(decode_map(book,b,v))return -1;
            for (j=0;j<book->dim;j++)
                a[i++]=v[j];
        }
    }
    else
    {
        int i,j;

        for(i=0;i<n;)
        {
            for (j=0;j<book->dim;j++)
                a[i++]=0;
        }
    }

    return 0;
}

long fmod_tremor_book_decodevv_add(fmod_tremor_codebook *book,float **a, long offset,int ch,  fmod_tremor_buffer *b,int n)
{
    if(book->used_entries>0)
    {
        float *v = (float *)alloca(sizeof(*v)*book->dim);
        long i,j;
        int chptr=0;

        for(i=offset;i<offset+n;)
        {
            if(decode_map(book,b,v))return -1;
            for (j=0;j<book->dim;j++)
            {
                a[chptr++][i]+=v[j];
                if(chptr==ch)
                {
                    chptr=0;
                    i++;
                }
            }
        }
    }

    return 0;
}

#endif