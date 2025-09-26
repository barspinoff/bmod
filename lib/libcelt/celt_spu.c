#include "fmod_types.h"
#include "../../src/fmod_settings.h"

#include "arch.h"

#include "os_support.h"
#include "mdct.h"
#include <math.h>
#include "celt.h"
#include "pitch.h"
#include "bands.h"
#include "modes.h"
#include "entcode.h"
#include "quant_bands.h"
#include "rate.h"
#include "stack_alloc.h"
#include "mathops.h"
#include "float_cast.h"
#include <stdarg.h>
#include "plc.h"
#include "vq.h"

#include <assert.h>

#ifdef FMOD_CELT_OPTIMISATIONS_SIMD

static const unsigned int FMOD_ALIGN16(MERGE_HIGH[]) = { 0x00010203, 0x10111213, 0x04050607, 0x14151617 };
static const unsigned int FMOD_ALIGN16(MERGE_LOW[]) = { 0x08090A0B, 0x18191A1B, 0x0C0D0E0F, 0x1C1D1E1F };
static const float FMOD_ALIGN16(INV_SCALE[]) = { 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE };

void deemphasis(float *in[], float *pcm, int N, int _C, int downsample, const float *coef, float *mem)
{	
	assert(coef[1] == 0); // optimised for 44100 sampling rate
	assert((float*)FMOD_ALIGNPOINTER(pcm, 16) == pcm);
	assert((float*)FMOD_ALIGNPOINTER(coef, 16) == coef);

	if (_C == 1)
	{
		int j;
		float scale;
		float * FMOD_RESTRICT x;
		float  * FMOD_RESTRICT y;
		float m = mem[0];
		x = in[0];
		assert((float*)FMOD_ALIGNPOINTER(x, 16) == x);
		y = pcm;
		scale = coef[3] * (1/CELT_SIG_SCALE);
		for (j=0;j<N;j++)
		{
			// TODO: unroll four iterations similarly to the stereo case but
			// rotating m through all four elements

			float tmp = *x + m;
			m = (coef[0] * tmp);
			x++;
			*y = tmp * scale;
			y++;
		}
		mem[0] = m;
	}
	else
	{
		// optimised for two channel
		qword m, tmp, c0, c1, c3, x0, x1, siglo, sighi, y0, y1;
		qword mrgh, mrgl, inv_scale;
		int j;

		qword * FMOD_RESTRICT px0;
		qword * FMOD_RESTRICT px1;
		qword  * FMOD_RESTRICT py;

		assert(_C == 2);

		mrgh = *(qword*) MERGE_HIGH;
		mrgl = *(qword*) MERGE_LOW;
		inv_scale = *(qword*) INV_SCALE;

		px0 = (qword*)in[0];
		px1 = (qword*)in[1];
		assert((qword*)FMOD_ALIGNPOINTER(px0, 16) == px0);
		assert((qword*)FMOD_ALIGNPOINTER(px1, 16) == px1);
		py = (qword*) pcm;

		m = *(qword*)mem;


		c0 = *(qword*)coef;

		c1 = si_shufb(c0, c0, si_iohl(si_ilhu(0x0405), 0x0607));
		c3 = si_shufb(c0, c0, si_iohl(si_ilhu(0x0809), 0x0A0B));
		c0 = si_shufb(c0, c0, si_ila(0x10204));

		c3 = si_fm(inv_scale, c3);

		for (j=0;j<N;j+=4)
		{
			x0 = *px0;
			x1 = *px1;

			sighi = si_shufb(x0, x1, mrgh);
			siglo = si_shufb(x0, x1, mrgl);

			tmp = si_fa(sighi, m);
			m = si_fm(c0, tmp);

			m = si_rotqmbyi(m, -8);

			tmp = si_fa(tmp, m);
			m = si_fm(c0, tmp);

			y0 = si_fm(c3, tmp);

			m = si_shlqbyi(m, 8);

			tmp = si_fa(siglo, m);
			m = si_fm(c0, tmp);

			m = si_rotqmbyi(m, -8);

			tmp = si_fa(tmp, m);
			m = si_fm(c0, tmp);

			y1 = si_fm(c3, tmp);

			m = si_shlqbyi(m, 8);

			py[0] = y0;
			py[1] = y1;

			px0++;
			px1++;
			py += 2;

		}

		*((qword*)mem) = m;
	}
}

const vec_ushort8 GATHER_SHORTS = { 0x0001, 0x0405, 0x0809, 0x0C0D, 0x1011, 0x1415, 0x1819, 0x1C1D };

void float_to_int16(short * pout, float* pin, int length)
{
	qword* pinq = (qword*) pin;
	qword* poutq = (qword*) pout;
	qword in0, in1, out;

	while (length > 0)
	{
		in0 = si_cflts(pinq[0], 31);
		in1 = si_cflts(pinq[1], 31);

		*poutq = si_shufb(in0, in1, (qword)GATHER_SHORTS);

		pinq += 2;
		poutq++;
		length -= 8;
	}
}

/** Compute the IMDCT and apply window for all sub-frames and 
    all channels in a frame */
void compute_inv_mdcts(const CELTMode *mode, int shortBlocks, celt_sig *X,
      celt_sig * celt_restrict out_mem[],
      celt_sig * celt_restrict overlap_mem[], int _C, int LM)
{
   int c;
   const int C = CHANNELS(_C);
   const int N = mode->shortMdctSize<<LM;
   const int overlap = OVERLAP(mode);
   c=0; do {
      int j;
         VARDECL(celt_word32, x);
         VARDECL(celt_word32, tmp);
         int b;
         int N2 = N;
         int B = 1;
         SAVE_STACK;
         
         ALLOC(x, N+overlap, celt_word32);
         ALLOC(tmp, N, celt_word32);

         if (shortBlocks)
         {
            N2 = mode->shortMdctSize;
            B = shortBlocks;
         }
         /* Prevents problems from the imdct doing the overlap-add */
         CELT_MEMSET(x, 0, overlap);

         for (b=0;b<B;b++)
         {
            /* De-interleaving the sub-frames */
            for (j=0;j<N2;j++)
               tmp[j] = X[(j*B+b)+c*N2*B];
            clt_mdct_backward(&mode->mdct, tmp, x+N2*b, mode->window, overlap, shortBlocks ? mode->maxLM : mode->maxLM-LM);
         }

		 qword FMOD_RESTRICT* qx = (qword*) x;
		 qword FMOD_RESTRICT* qout = (qword*) out_mem[c];
		 qword FMOD_RESTRICT* qoverlap = (qword*) overlap_mem[c];

         for (j=0;j<overlap/4;j++)
		 {
			 qout[j] = si_fa(qx[j], qoverlap[j]);
		 }
         for (;j<N/4;j++)
		 {
			qout[j] = qx[j];
		 }
         for (j=0;j<overlap/4;j++)
		 {
		    qoverlap[j] = qx[N/4+j];
		 }
         RESTORE_STACK;
   } while (++c<C);
}

#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD