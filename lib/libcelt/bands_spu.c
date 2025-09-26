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


#ifdef FMOD_CELT_OPTIMISATIONS_SIMD

const vec_float4 SQRT_TWO_EVEN = { .70710678f, .70710678f, .70710678f, .70710678f };
const vec_float4 SQRT_TWO_ODD = { .70710678f, -.70710678f, .70710678f, -.70710678f };
const vec_uint4 SHUFF_EVEN = { 0x00010203, 0x00010203, 0x08090A0B, 0x08090A0B };
const vec_uint4 SHUFF_ODD = { 0x04050607, 0x04050607, 0x0C0D0E0F, 0x0C0D0E0F };
const vec_uint4 SHUFF_LOW = { 0x00010203, 0x04050607, 0x00010203, 0x04050607 };
const vec_uint4 SHUFF_HIGH = { 0x08090A0B, 0x0C0D0E0F, 0x08090A0B, 0x0C0D0E0F };
const vec_float4 SQRT_TWO_LOW = { .70710678f, .70710678f, .70710678f, .70710678f };
const vec_float4 SQRT_TWO_HIGH = { .70710678f, .70710678f, -.70710678f, -.70710678f };

void haar1(celt_norm *X, int N0, int stride)
{
	if (stride == 1)
	{
		int j;
		qword x, even, odd;
		qword* qx = (qword*) X;
		for (j = 0; j < N0/4; j++)
		{
			x = qx[j];
			even = si_shufb(x, x, (qword) SHUFF_EVEN);
			odd = si_shufb(x, x, (qword) SHUFF_ODD);
			even = si_fm(even, (qword) SQRT_TWO_EVEN);
			odd = si_fm(odd, (qword) SQRT_TWO_ODD);
			x = si_fa(odd, even);
			qx[j] = x;		
		}
	}
	else // stride == 2
	{
		int j;
		qword x, low, high;
		qword* qx = (qword*) X;
		for (j = 0; j < N0/2; j++)
		{
			x = qx[j];
			low = si_shufb(x, x, (qword) SHUFF_LOW);
			high = si_shufb(x, x, (qword) SHUFF_HIGH);
			low = si_fm(low, (qword) SQRT_TWO_LOW);
			high = si_fm(high, (qword) SQRT_TWO_HIGH);
			x = si_fa(low, high);
			qx[j] = x;			
		}
	}
}
void denormalise_bands(const CELTMode *m, const celt_norm * celt_restrict X, celt_sig * celt_restrict freq, const celt_ener *bank, int end, int _C, int M)
{
   int i, c, N;
   const celt_int16 *eBands = m->eBands;
   const int C = CHANNELS(_C);
   qword zero = si_il(0);
   N = M*m->shortMdctSize;
   celt_assert2(C<=2, "denormalise_bands() not implemented for >2 channels");
   c=0; do {
      qword * FMOD_RESTRICT f;
      const qword * FMOD_RESTRICT x;
      f = (qword *) (freq+c*N);
      x = (const qword *) (X+c*N);
      for (i=0;i<end;i++)
      {
         int j, band_end;
         qword g = si_from_float(bank[i+c*m->nbEBands]);
		 g = si_shufb(g, g, si_ila(0x010203));

         j=M*eBands[i];
         band_end = M*eBands[i+1];
         
		 do {
            *f++ = si_fm(*x, g);
            x++;
         } while ((j+=4)<band_end);
      }
      for (i=M*eBands[m->nbEBands];i<N;i+=4)
         *f++ = zero;
   } while (++c<C);
}

#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD