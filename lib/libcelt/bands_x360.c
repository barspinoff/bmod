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

const float FMOD_ALIGN16(SQRT_TWO_EVEN[]) = { .70710678f, .70710678f, .70710678f, .70710678f };
const float FMOD_ALIGN16(SQRT_TWO_ODD[]) = { .70710678f, -.70710678f, .70710678f, -.70710678f };
const unsigned int FMOD_ALIGN16(SHUFF_EVEN[]) = { 0x00010203, 0x00010203, 0x08090A0B, 0x08090A0B };
const unsigned int FMOD_ALIGN16(SHUFF_ODD[]) = { 0x04050607, 0x04050607, 0x0C0D0E0F, 0x0C0D0E0F };
const unsigned int FMOD_ALIGN16(SHUFF_LOW[]) = { 0x00010203, 0x04050607, 0x00010203, 0x04050607 };
const unsigned int FMOD_ALIGN16(SHUFF_HIGH[]) = { 0x08090A0B, 0x0C0D0E0F, 0x08090A0B, 0x0C0D0E0F };
const float FMOD_ALIGN16(SQRT_TWO_LOW[]) = { .70710678f, .70710678f, .70710678f, .70710678f };
const float FMOD_ALIGN16(SQRT_TWO_HIGH[]) = { .70710678f, .70710678f, -.70710678f, -.70710678f };

void haar1(celt_norm *X, int N0, int stride)
{
	if (stride == 1)
	{		
		__vector4 shuff_even = *(__vector4*) SHUFF_EVEN;
		__vector4 shuff_odd = *(__vector4*) SHUFF_ODD;
		__vector4 sqrt_two_even = *(__vector4*) SQRT_TWO_EVEN;
		__vector4 sqrt_two_odd = *(__vector4*) SQRT_TWO_ODD;

		int j;
		__vector4 x, even, odd;
		__vector4* vx = (__vector4*) X;
		for (j = 0; j < N0/4; j++)
		{
			x = vx[j];
			even = __vperm(x, x, shuff_even);
			odd = __vperm(x, x, shuff_odd);
			even = __vmulfp(even, sqrt_two_even);
			odd = __vmulfp(odd, sqrt_two_odd);
			x = __vaddfp(odd, even);
			vx[j] = x;		
		}
	}
	else // stride == 2
	{
		__vector4 shuff_high = *(__vector4*) SHUFF_HIGH;
		__vector4 shuff_low = *(__vector4*) SHUFF_LOW;
		__vector4 sqrt_two_high = *(__vector4*) SQRT_TWO_HIGH;
		__vector4 sqrt_two_low = *(__vector4*) SQRT_TWO_LOW;

		int j;
		__vector4 x, low, high;
		__vector4* vx = (__vector4*) X;
		for (j = 0; j < N0/2; j++)
		{
			x = vx[j];
			low = __vperm(x, x, shuff_low);
			high = __vperm(x, x, shuff_high);
			low = __vmulfp(low, sqrt_two_low);
			high = __vmulfp(high, sqrt_two_high);
			x = __vaddfp(low, high);
			vx[j] = x;			
		}
	}
}

void denormalise_bands(const CELTMode *m, const celt_norm * celt_restrict X, celt_sig * celt_restrict freq, const celt_ener *bank, int end, int _C, int M)
{
   int i, c, N;
   const celt_int16 *eBands = m->eBands;
   const int C = CHANNELS(_C);
   __vector4 zero = __vzero();
   N = M*m->shortMdctSize;
   celt_assert2(C<=2, "denormalise_bands() not implemented for >2 channels");
   c=0; do {
      __vector4 * FMOD_RESTRICT f;
      const __vector4 * FMOD_RESTRICT x;
      f = (__vector4 *) (freq+c*N);
      x = (const __vector4 *) (X+c*N);
      for (i=0;i<end;i++)
      {
         int j, band_end;
         __vector4 g =  __lvlx(&bank[i+c*m->nbEBands], 0);
		 g = __vspltw(g,0);

         j=M*eBands[i];
         band_end = M*eBands[i+1];
         
		 do {
            *f++ = __vmulfp(*x, g);
            x++;
         } while ((j+=4)<band_end);
      }
      for (i=M*eBands[m->nbEBands];i<N;i+=4)
         *f++ = zero;
   } while (++c<C);
}

#endif // #ifdef FMOD_CELT_OPTIMISATIONS_SIMD