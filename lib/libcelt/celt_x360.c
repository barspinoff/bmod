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

static const unsigned int FMOD_ALIGN16(SHIFT_AMOUNT)[] = { 0, 0, 0, 64 };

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
		static const __vector4 scale = { 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE, 1 / CELT_SIG_SCALE };
		__vector4 m, tmp, c0, c1, c3, x0, x1, siglo, sighi, shiftamt, y0, y1;
		int j;

		float * FMOD_RESTRICT px0;
		float * FMOD_RESTRICT px1;
		float  * FMOD_RESTRICT py;

		assert(_C == 2);

		shiftamt = *(__vector4*) SHIFT_AMOUNT;

		px0 = in[0];
		px1 = in[1];
		assert((float*)FMOD_ALIGNPOINTER(px0, 16) == px0);
		assert((float*)FMOD_ALIGNPOINTER(px1, 16) == px1);
		py = pcm;

		m = __vzero();
		m.x = mem[0];
		m.y = mem[1];
		c0 = __lvx(coef, 0);
		c1 = __vspltw(c0, 1);
		c3 = __vspltw(c0, 3);
		c0 = __vspltw(c0, 0);

		c3 = __vmulfp(scale, c3);

		for (j=0;j<N;j+=4)
		{
			x0 = __lvx(px0, 0);
			x1 = __lvx(px1, 0);

			sighi = __vmrghw(x0, x1);
			siglo = __vmrglw(x0, x1);

			tmp = __vaddfp(sighi, m);
			m = __vmulfp(c0, tmp);

			m = __vsro(m, shiftamt);

			tmp = __vaddfp(tmp, m);
			m = __vmulfp(c0, tmp);

			y0 = __vmulfp(c3, tmp);

			m = __vslo(m, shiftamt);

			tmp = __vaddfp(siglo, m);
			m = __vmulfp(c0, tmp);

			m = __vsro(m, shiftamt);

			tmp = __vaddfp(tmp, m);
			m = __vmulfp(c0, tmp);

			y1 = __vmulfp(c3, tmp);

			m = __vslo(m, shiftamt);

			__stvx(y0, py, 0);
			__stvx(y1, py, 16);

			px0 += 4;
			px1 += 4;
			py += 8;

		}

		mem[0] = m.x;
		mem[1] = m.y;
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
		__vector4* FMOD_RESTRICT vx;
		__vector4* FMOD_RESTRICT vout;
		__vector4* FMOD_RESTRICT voverlap;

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

		 vx = (__vector4*) x;
		 vout = (__vector4*) out_mem[c];
		 voverlap = (__vector4*) overlap_mem[c];

         for (j=0;j<overlap/4;j++)
		 {
			 vout[j] = __vaddfp(vx[j], voverlap[j]);
		 }
         for (;j<N/4;j++)
		 {
			vout[j] = vx[j];
		 }
         for (j=0;j<overlap/4;j++)
		 {
		    voverlap[j] = vx[N/4+j];
		 }
         RESTORE_STACK;
   } while (++c<C);
}

const unsigned short FMOD_ALIGN16(GATHER_SHORTS[]) = { 0x0001, 0x0405, 0x0809, 0x0C0D, 0x1011, 0x1415, 0x1819, 0x1C1D };

void float_to_int16(short * pout, float* pin, int length)
{
	__vector4* pinq = (__vector4*) pin;
	__vector4* poutq = (__vector4*) pout;
	__vector4 in0, in1, out, gather_shorts;

	gather_shorts = *(__vector4*) GATHER_SHORTS;

	while (length > 0)
	{
		in0 = __vctsxs(pinq[0], 31);
		in1 = __vctsxs(pinq[1], 31);

		*poutq = __vperm(in0, in1, gather_shorts);

		pinq += 2;
		poutq++;
		length -= 8;
	}
}

#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD