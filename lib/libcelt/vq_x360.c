#include "../../src/fmod_settings.h"
#include "fmod_types.h"

#include "vq.h"
#include "cwrs.h"
#include "stack_alloc.h"

#include <assert.h>

#ifdef FMOD_CELT_OPTIMISATIONS_SIMD

unsigned extract_collapse_mask(int *iy, int N, int B);
void exp_rotation(celt_norm *X, int len, int dir, int stride, int K, int spread);

void normalise_residual(int * FMOD_RESTRICT iy, float * FMOD_RESTRICT X, int N, __vector4 Ryy, float gain)
{
	int i;
	int r;

	__vector4 vyf, vg, vx, vryy, vyi, vsr;

	assert(!((unsigned)iy & 0xF));

	vryy = __vspltw(Ryy, 0);

	vg = __lvlx(&gain, 0);
	vg = __vspltw(vg, 0);
	vg = __vmulfp(__vrsqrtefp(vryy), vg); // NOTE: could use newton-raphson refinement of rsqrt estimate for better accuracy

	i=0;
	while ((i+3) < N)
	{
		// Load up four int32 values, convert to float and then multiply in the gain
		vyi = __lvlx((float*)iy, i*4);
		vyf = __vcfsx(vyi, 0);
		vx = __vmulfp(vyf, vg);

		// Because the X buffer is being recursively  split in half
		// we can't guarantee proper alignment
		__storeunalignedvector(vx, X + i);
		
		i += 4;
	}

	// Process the remaining (N % 4) elements and store
	// them to memory individualy
	r = N-i;
	if (r)
	{
		vyi = __lvlx((float*)iy, i*4);
		vyf = __vcfsx(vyi, 0);
		vx = __vmulfp(vyf, vg);

		vsr = __lvsr(X, i*4);
		vx = __vperm(vx, vx, vsr);
		switch (r)
		{
		case 3:
			__stvewx(vx, X, (i+2)*4);
		case 2:
			__stvewx(vx, X, (i+1)*4);
		case 1:
			__stvewx(vx, X, (i)*4);
		}
	}
}

unsigned alg_unquant(float *X, int N, int K, int spread, int B, ec_dec *dec, float gain)
{
   int i;
   int alignedN;
   unsigned collapse_mask;
   int* iy_aligned;
   __vector4 vni;
   __vector4 vn, vsum, vRyy;
   VARDECL(int, iy);
   SAVE_STACK;

   celt_assert2(K!=0, "alg_unquant() needs at least one pulse");

   // round up N to the nearest four
   alignedN = (N + 3) & ~0x3;

   ALLOC(iy, alignedN, int);

   // round up the allocated stack space to the next 16 byte boundary
   iy_aligned = (int*)((size_t)((iy + 3)) & ~0xF);

   // fill the last vector element with zero so we don't have to 
   // do any special handling when N isn't a multiple of four.
   __stvx(__vzero(), iy_aligned, (alignedN - 4) * 4);

   decode_pulses(iy_aligned, N, K, dec);

   i=0;
   vsum = __vzero();

   while (i < alignedN)
   {
	   // load four ints, convert to float, and then add the square to the accumulator
	   vni = __lvlx(iy_aligned, i*4);
	   vn = __vcfsx(vni, 0);
	   vsum = __vmaddfp(vn, vn, vsum);
	   i+= 4;
   }
   
   // add horizontally across all the elements of the accumulator
   vRyy = __vaddfp(vsum, __vaddfp(__vspltw(vsum, 1), __vaddfp(__vspltw(vsum, 2), __vspltw(vsum, 3))));

   normalise_residual(iy_aligned, X, N, vRyy, gain);
   exp_rotation(X, N, -1, B, K, spread);
   collapse_mask = extract_collapse_mask(iy, N, B);
   
   return collapse_mask;
}

#endif
