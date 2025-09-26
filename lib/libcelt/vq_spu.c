#include "../../src/fmod_settings.h"
#include "fmod_types.h"

#include "vq.h"
#include "cwrs.h"
#include "stack_alloc.h"

#include "mathops.h"

#include <assert.h>

#ifdef FMOD_CELT_OPTIMISATIONS_SIMD

void exp_rotation(celt_norm *X, int len, int dir, int stride, int K, int spread);

unsigned extract_collapse_mask(int *iy, int N, int B)
{
   unsigned collapse_mask;
   int N0;
   int i;
   qword y,z,eqz,ceqz;
   z = si_il(0);
   if (B<=1)
      return 1;
   N0 = N/B;
   collapse_mask = 0;
   i=0; do {
      int j;
	  eqz = ceqz = z;
      j=0; do {
		  eqz = si_or(eqz, ceqz);
		  y = *((qword*)(iy + (i*N0+j)));
		  ceqz = si_ceq(y,z);
      } while ((j+=4)<N0);
	  j -= N0;	
	  ceqz = si_and(ceqz, si_shlqby(si_fsmbi(0xFFFF), si_from_int(j*4)));
	  eqz = si_or(eqz, ceqz);

	  eqz = si_andi(si_orx(eqz), 1);
	  collapse_mask |= si_to_uint(eqz)<<i;
   } while (++i<B);
   return collapse_mask;
}

void normalise_residual(qword * FMOD_RESTRICT iy, float * FMOD_RESTRICT X, int N, qword Ryy, float gain)
{
	int i;
	int r;

	qword vyf, vg, vx, vryy, vyi, vsr, masklo, maskhi, rotlo, rothi, lo, hi, lo_ptr, vxlo, vxhi, partialmask;

	assert(!((unsigned)iy & 0xF));

	vryy = si_shufb(Ryy, Ryy, si_ila(0x10203));

	vg =  si_from_float(gain);
	vg = si_shufb(vg, vg, si_ila(0x10203));

	vg = si_fm(si_fi(vryy, si_frsqest(vryy)), vg);	// vryy must be positive
													// NOTE: could use newton-raphson refinement of rsqrt estimate for better accuracy

	lo_ptr = si_from_ptr(X);
	lo = si_lqd(lo_ptr, 0);
	hi = si_lqd(lo_ptr, 16);


	rotlo = si_sfi(si_andi(lo_ptr, 0xF), 0);
	rothi = si_andi(rotlo, 0xF);
	masklo = si_rotqmby(si_fsmbi(0xFFFF), rotlo);
	maskhi = si_xor(si_fsmbi(0xFFFF), masklo);

	i=0;
	while ((i+3) < N)
	{
		// Load up four int32 values, convert to float and then multiply in the gain
		vyi = iy[i/4];
		vyf = si_csflt(vyi, 0);
		vx = si_fm(vyf, vg);

		vxlo = si_rotqmby(vx, rotlo);
		vxhi = si_shlqby(vx, rothi);

		lo = si_selb(lo, vxlo, masklo);
		hi = si_selb(hi, vxhi, maskhi);

		si_stqd(lo, lo_ptr, 0);
		lo_ptr = si_ai(lo_ptr, 16);
		lo = hi;
		hi = si_lqd(lo_ptr, 16);
		
		i += 4;
	}

	// Process the remaining (N % 4) elements and store
	// them to memory individualy
	r = N-i;
	if (r)
	{
		partialmask = si_xor(si_fsmbi(0xFFFF), si_fsm(si_ai(si_shl(si_il(1), si_from_int(r)), -1)));
		masklo = si_rotqmby(partialmask, rotlo);
		maskhi = si_shlqby(partialmask, rothi);

		vyi = iy[i/4];
		vyf = si_csflt(vyi, 0);
		vx = si_fm(vyf, vg);

		vxlo = si_rotqmby(vx, rotlo);
		vxhi = si_shlqby(vx, rothi);

		lo = si_selb(lo, vxlo, masklo);
		hi = si_selb(hi, vxhi, maskhi);

		si_stqd(hi, lo_ptr, 16);
	}
	
	si_stqd(lo, lo_ptr, 0);
}

unsigned alg_unquant(float *X, int N, int K, int spread, int B, ec_dec *dec, float gain)
{
   int i;
   int N4;
   unsigned collapse_mask;
   qword vni;
   qword vn, vsum, vRyy, zero;
   VARDECL(qword, iy);
   SAVE_STACK;

   celt_assert2(K!=0, "alg_unquant() needs at least one pulse");

   zero = si_il(0);

   // round up N to the nearest quadword count
   N4 = (N + 3) >> 2;

   ALLOC(iy, N4, qword);

   // fill the last vector element with zero so we don't have to 
   // do any special handling when N isn't a multiple of four.
   iy[N4-1] = zero;

   decode_pulses((int*)iy, N, K, dec);

   i=0;
   vsum = zero;

   while (i < N4)
   {
	   // load four ints, convert to float, and then add the square to the accumulator
	   vni = iy[i];
	   vn = si_csflt(vni, 0);
	   vsum = si_fma(vn, vn, vsum);
	   i++;
   }
   
   // add horizontally across all the elements of the accumulator
   vRyy = si_fa(vsum, si_shlqbyi(vsum, 8));
   vRyy = si_fa(vRyy, si_shlqbyi(vRyy, 4));

   normalise_residual(iy, X, N, vRyy, gain);

   exp_rotation(X, N, -1, B, K, spread);
   collapse_mask = extract_collapse_mask((int*)iy, N, B);
   
   return collapse_mask;
}

#endif
