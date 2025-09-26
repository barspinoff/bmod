
#include <fmod_settings.h>

#if defined(FMOD_VORBIS_OPTIMISATIONS)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "tremor_codec.h"
#include "tremor_os.h"
#include "tremor_misc.h"

#include "fmod_simd_util.h"

#define cPI3_8 .38268343236508977175F
#define cPI2_8 .70710678118654752441F
#define cPI1_8 .92387953251128675613F

static const fmod_simdu4 complex_mul_shuffle0 = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD3 };
static const fmod_simdu4 complex_mul_shuffle1 = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD2 };
static const fmod_simdu4 complex_mul_shuffle2 = { SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD2 };

static const fmod_simdf4 complex_mul_signs = { 0.0f, -0.0f, 0.0f, -0.0f };

static inline fmod_simd complex_mul(fmod_simd in, fmod_simd factors) __attribute__((force_inline));
static inline fmod_simd complex_mul(fmod_simd in, fmod_simd factors)
{
    const fmod_simd temp0 = fmod_simd_shuffle(in, in, fmod_simd_from_uint4(complex_mul_shuffle0));
    const fmod_simd temp1 = fmod_simd_shuffle(factors, factors, fmod_simd_from_uint4(complex_mul_shuffle1));
    const fmod_simd temp2 = fmod_simd_shuffle(in, in, fmod_simd_from_uint4(complex_mul_shuffle2));
    const fmod_simd temp3 = fmod_simd_mulf(temp0, temp1);
    const fmod_simd temp4 = fmod_simd_xor(factors, fmod_simd_from_float4(complex_mul_signs));
    const fmod_simd out = fmod_simd_maddf(temp2, temp4, temp3);
    return out;
}

static const fmod_simdf4 butterfly_8_signs0 = { -1.0f, -1.0f,  1.0f,  1.0f };
static const fmod_simdf4 butterfly_8_signs1 = {  1.0f, -1.0f, -1.0f,  1.0f };

static const fmod_simdu4 butterfly_8_shuffle0 = { SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD1 };
static const fmod_simdu4 butterfly_8_shuffle1 = { SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3 };
static const fmod_simdu4 butterfly_8_shuffle2 = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0 };
static const fmod_simdu4 butterfly_8_shuffle3 = { SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3 };

void mdct_butterfly_8(float* x)
{
    const fmod_simd in0 = fmod_simd_loadoffset(x, 0);
    const fmod_simd in1 = fmod_simd_loadoffset(x, 16);

    const fmod_simd temp0 = fmod_simd_addf(in1, in0);
    const fmod_simd temp1 = fmod_simd_subf(in1, in0);

    const fmod_simd temp2 = fmod_simd_shuffle(temp0, temp0, fmod_simd_from_uint4(butterfly_8_shuffle0));
    const fmod_simd temp3 = fmod_simd_shuffle(temp0, temp0, fmod_simd_from_uint4(butterfly_8_shuffle1));
    const fmod_simd out1 = fmod_simd_maddf(temp2, fmod_simd_from_float4(butterfly_8_signs0), temp3);
    
    const fmod_simd temp4 = fmod_simd_shuffle(temp1, temp1, fmod_simd_from_uint4(butterfly_8_shuffle2));
    const fmod_simd temp5 = fmod_simd_shuffle(temp1, temp1, fmod_simd_from_uint4(butterfly_8_shuffle3));    
    const fmod_simd out0 = fmod_simd_maddf(temp4, fmod_simd_from_float4(butterfly_8_signs1), temp5);    

    fmod_simd_storeoffset(x, 0, out0);
    fmod_simd_storeoffset(x, 16, out1);
}

static const fmod_simdf4 butterfly_16_twiddles_0 = { cPI2_8, cPI2_8, 0, 1 };
static const fmod_simdf4 butterfly_16_twiddles_1 = { cPI2_8, -cPI2_8, 1, 0 };

static void mdct_butterfly_16(float *x)
{    
    const fmod_simd in0 = fmod_simd_loadoffset(x, 0);
    const fmod_simd in1 = fmod_simd_loadoffset(x, 16);
    const fmod_simd in2 = fmod_simd_loadoffset(x, 32);
    const fmod_simd in3 = fmod_simd_loadoffset(x, 48);    
    
    const fmod_simd temp0 = fmod_simd_subf(in0, in2);                                
    const fmod_simd out0 = complex_mul(temp0, fmod_simd_from_float4(butterfly_16_twiddles_0));

    const fmod_simd temp1 = fmod_simd_subf(in3, in1);            
    const fmod_simd out1 = complex_mul(temp1, fmod_simd_from_float4(butterfly_16_twiddles_1));

    const fmod_simd out2 = fmod_simd_addf(in2, in0);

    const fmod_simd out3 = fmod_simd_addf(in3, in1);           
        
    fmod_simd_storeoffset(x, 0, out0);
    fmod_simd_storeoffset(x, 16, out1);
    fmod_simd_storeoffset(x, 32, out2);
    fmod_simd_storeoffset(x, 48, out3);

    mdct_butterfly_8(x);
    mdct_butterfly_8(x+8);
}

static const fmod_simdf4 butterfly_32_twiddles_0 = { cPI1_8, -cPI3_8, 1, 0 };
static const fmod_simdf4 butterfly_32_twiddles_1 = { cPI3_8, -cPI1_8, cPI2_8, -cPI2_8 };
static const fmod_simdf4 butterfly_32_twiddles_2 = { -cPI3_8, -cPI1_8, 0, -1 };
static const fmod_simdf4 butterfly_32_twiddles_3 = { cPI1_8, cPI3_8, cPI2_8, cPI2_8 };


static void mdct_butterfly_32(float *x)
{
    const fmod_simd in0 = fmod_simd_loadoffset(x, 0);
    const fmod_simd in1 = fmod_simd_loadoffset(x, 16);
    const fmod_simd in2 = fmod_simd_loadoffset(x, 32);
    const fmod_simd in3 = fmod_simd_loadoffset(x, 48);
    const fmod_simd in4 = fmod_simd_loadoffset(x, 64);
    const fmod_simd in5 = fmod_simd_loadoffset(x, 80);
    const fmod_simd in6 = fmod_simd_loadoffset(x, 96);
    const fmod_simd in7 = fmod_simd_loadoffset(x, 112);

    const fmod_simd temp0 = fmod_simd_subf(in7, in3);
    const fmod_simd out3 = complex_mul(temp0, fmod_simd_from_float4(butterfly_32_twiddles_0));
    const fmod_simd out7 = fmod_simd_addf(in7, in3); 

    const fmod_simd temp1 = fmod_simd_subf(in6, in2);
    const fmod_simd out2 = complex_mul(temp1, fmod_simd_from_float4(butterfly_32_twiddles_1));
    const fmod_simd out6 = fmod_simd_addf(in6, in2);  

    const fmod_simd temp2 = fmod_simd_subf(in5, in1);
    const fmod_simd out1 = complex_mul(temp2, fmod_simd_from_float4(butterfly_32_twiddles_2));
    const fmod_simd out5 = fmod_simd_addf(in5, in1); 

    const fmod_simd temp3 = fmod_simd_subf(in0, in4);
    const fmod_simd out0 = complex_mul(temp3, fmod_simd_from_float4(butterfly_32_twiddles_3));
    const fmod_simd out4 = fmod_simd_addf(in0, in4);                                                      
        
    fmod_simd_storeoffset(x, 0, out0);
    fmod_simd_storeoffset(x, 16, out1);
    fmod_simd_storeoffset(x, 32, out2);
    fmod_simd_storeoffset(x, 48, out3);
    fmod_simd_storeoffset(x, 64, out4);
    fmod_simd_storeoffset(x, 80, out5);
    fmod_simd_storeoffset(x, 96, out6);
    fmod_simd_storeoffset(x, 112, out7);

    mdct_butterfly_16(x);
    mdct_butterfly_16(x+16);
}


static void mdct_butterfly_generic(float *T, float *x, int points, int trigint)
{
    float *x1 = x + points - 8;
    float *x2 = x + (points>>1) - 8;
    
    do
    {
        const fmod_simd in00 = fmod_simd_loadoffset(x1, 0);
        const fmod_simd in01 = fmod_simd_loadoffset(x1, 16);
        const fmod_simd in10 = fmod_simd_loadoffset(x2, 0);
        const fmod_simd in11 = fmod_simd_loadoffset(x2, 16);

        const fmod_simd trig0 = fmod_simd_loadoffset(T, 0);
        const fmod_simd trig1 = fmod_simd_loadoffset(T, trigint*4);
        const fmod_simd trig2 = fmod_simd_loadoffset(T, trigint*8);
        const fmod_simd trig3 = fmod_simd_loadoffset(T, trigint*12);

        const fmod_simd temp0 = fmod_simd_subf(in01, in11);
        const fmod_simd trig00 = fmod_simd_gatherxy(trig1, trig0);
        const fmod_simd out11 = complex_mul(temp0, trig00);
        const fmod_simd out01 = fmod_simd_addf(in01, in11);

        const fmod_simd temp1 = fmod_simd_subf(in00, in10);
        const fmod_simd trig11 = fmod_simd_gatherxy(trig3, trig2);
        const fmod_simd out10 = complex_mul(temp1, trig11);
        const fmod_simd out00 = fmod_simd_addf(in00, in10);
        
        fmod_simd_storeoffset(x1, 0, out00);
        fmod_simd_storeoffset(x1, 16, out01);
        fmod_simd_storeoffset(x2, 0, out10);
        fmod_simd_storeoffset(x2, 16, out11);
        

        T+=trigint*4;
        x1-=8;
        x2-=8;
    } while(x2>=x);
}

static void mdct_butterflies(float *trig, float *x, int stages, int points)
{
    float *T=trig;
    int i,j;

    for(i=0;--stages>0;i++)
    {
        for(j=0;j<(1<<i);j++)
        {
            mdct_butterfly_generic(T,x+(points>>i)*j,points>>i,4<<i);
        }
    }

    for(j=0;j<points;j+=32)
    {
        mdct_butterfly_32(x+j);
    }
}

static const fmod_simdu4 mdct_bitreverse_trig = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD2 };
static const fmod_simdu4 mdct_bitreverse_out = { SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD1 };
static const fmod_simdf4 mdct_bitreverse_signs0 = { -0.0f, 0.0f, -0.0f, 0.0f };
static const fmod_simdf4 mdct_bitreverse_signs1 = { 0.0f, -0.0f, 0.0f, -0.0f };

static void mdct_bitreverse(float *trig, int* bitrev, int n, float *in, float *out)
{
    fmod_simd *bit = (fmod_simd*)bitrev;
    fmod_simd* w0 = (fmod_simd*)(out);
    fmod_simd* w1 = (fmod_simd*)(out+(n>>2));
    fmod_simd* w2 = (fmod_simd*)(out+(n>>1));
    fmod_simd* w3 = (fmod_simd*)(out+(n>>2));
    fmod_simd* T0 = (fmod_simd*)(trig+n);
    fmod_simd* T1 = (fmod_simd*)(trig + n + (n>>2));

    do
    {        
        w2--;                                           
        w1--;
        T1--;

        {
        const fmod_simd trig0 = fmod_simd_load(T0);
        const fmod_simd trig1 = fmod_simd_load(T1);
        const fmod_simd offset = fmod_simd_load(bit);

        const fmod_simd x0 = fmod_simd_loadoffset(in, fmod_simd_getword0(offset));           
        const fmod_simd x1 = fmod_simd_loadoffset(in, fmod_simd_getword1(offset));    
        const fmod_simd x2 = fmod_simd_loadoffset(in, fmod_simd_getword2(offset));           
        const fmod_simd x3 = fmod_simd_loadoffset(in, fmod_simd_getword3(offset));      
        
        const fmod_simd temp0 = fmod_simd_gatherwz(x0, x2);
        const fmod_simd temp1 = fmod_simd_xor(fmod_simd_gatheryx(x1, x3), fmod_simd_from_float4(mdct_bitreverse_signs0));
        const fmod_simd temp2 = fmod_simd_gatherwz(x3, x1);
        const fmod_simd temp3 = fmod_simd_xor(fmod_simd_gatheryx(x2, x0), fmod_simd_from_float4(mdct_bitreverse_signs0));
        const fmod_simd temp4 = fmod_simd_addf(temp0, temp1);
        const fmod_simd temp5 = fmod_simd_addf(temp2, temp3);

        
        const fmod_simd _trig0 = fmod_simd_shuffle(trig0, trig0, fmod_simd_from_uint4(mdct_bitreverse_trig));
        const fmod_simd temp6 = complex_mul(temp4, _trig0);        
        
        const fmod_simd _trig1 = fmod_simd_shuffle(trig1, trig1, fmod_simd_from_uint4(mdct_bitreverse_trig));
        const fmod_simd temp7 = complex_mul(temp5, _trig1);                                              
                                                  
        
        const fmod_simd temp8 = fmod_simd_subf(temp0, temp1);
        const fmod_simd temp9 = fmod_simd_subf(temp2, temp3);  

        const fmod_simd temp10 = fmod_simd_mulf(fmod_simd_halff(), temp8);
        const fmod_simd temp11 = fmod_simd_mulf(fmod_simd_halff(), temp9);

        const fmod_simd out0 = fmod_simd_addf(temp10, temp6);

        const fmod_simd _temp10 = fmod_simd_shuffle(temp10, temp10, fmod_simd_from_uint4(mdct_bitreverse_out));
        const fmod_simd _temp6 = fmod_simd_shuffle(temp6, temp6, fmod_simd_from_uint4(mdct_bitreverse_out));
        const fmod_simd out1 = fmod_simd_xor(fmod_simd_subf(_temp10, _temp6), fmod_simd_from_float4(mdct_bitreverse_signs1));

        const fmod_simd out2 = fmod_simd_addf(temp11, temp7);

        const fmod_simd _temp11 = fmod_simd_shuffle(temp11, temp11, fmod_simd_from_uint4(mdct_bitreverse_out));
        const fmod_simd _temp7 = fmod_simd_shuffle(temp7, temp7, fmod_simd_from_uint4(mdct_bitreverse_out));
        const fmod_simd out3 = fmod_simd_xor(fmod_simd_subf(_temp11, _temp7), fmod_simd_from_float4(mdct_bitreverse_signs1));

        fmod_simd_store(w0, out0);
        fmod_simd_store(w2, out1);
        fmod_simd_store(w1, out2);
        fmod_simd_store(w3, out3);
        }            
                                                           
        T0++;   
        w0++;
        w3++;                                    
        bit++;  
    } while(w0<w1);
}

extern float SmallBlock_Trig[];
extern int SmallBlock_BitRev[];

extern float LargeBlock_Trig[];
extern int LargeBlock_BitRev[];

static const fmod_simdu4 shuffle_in0_0 = { SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD1_WORD3, SHUFFLE_QWORD1_WORD1 };
static const fmod_simdu4 shuffle_in0_1 = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD1_WORD1, SHUFFLE_QWORD1_WORD3 };
static const fmod_simdu4 shuffle_in1_0 = { SHUFFLE_QWORD1_WORD0, SHUFFLE_QWORD1_WORD0, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD0 };
static const fmod_simdu4 shuffle_in1_1 = { SHUFFLE_QWORD1_WORD2, SHUFFLE_QWORD1_WORD2, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD2 };
static const fmod_simdu4 shuffle_trig0_0 = { SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD1 };
static const fmod_simdu4 shuffle_trig0_1 = { SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD0 };
static const fmod_simdu4 shuffle_trig1_0 = { SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD0 };
static const fmod_simdu4 shuffle_trig1_1 = { SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD1 };


static const fmod_simdu4 shuffle_post_0 = { SHUFFLE_QWORD0_WORD0, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD1_WORD0, SHUFFLE_QWORD1_WORD2 };
static const fmod_simdu4 shuffle_post_1 = { SHUFFLE_QWORD1_WORD2, SHUFFLE_QWORD1_WORD0, SHUFFLE_QWORD0_WORD2, SHUFFLE_QWORD0_WORD0 };
static const fmod_simdu4 shuffle_post_2 = { SHUFFLE_QWORD0_WORD1, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD1_WORD1, SHUFFLE_QWORD1_WORD3 };
static const fmod_simdu4 shuffle_post_3 = { SHUFFLE_QWORD1_WORD3, SHUFFLE_QWORD1_WORD1, SHUFFLE_QWORD0_WORD3, SHUFFLE_QWORD0_WORD1 };

static const fmod_simdf4 signs = { -1.0f, 1.0f, -1.0f, 1.0f };

void fmod_tremor_mdct_backward(int blocktype, float *data)
{
    // Setup for FMOD fixed block sizes
    int n= blocktype ? 2048 : 256;
    float* trig = blocktype ? LargeBlock_Trig : SmallBlock_Trig;
    int* bitrev = blocktype ? LargeBlock_BitRev : SmallBlock_BitRev;
    int stages =  blocktype ? 6 : 3;

    float *temp0 = (float*) alloca((n>>1) * sizeof(float));
    float *temp1 = (float*) alloca((n>>1) * sizeof(float));
    
    int n2=n>>1;
    int n4=n>>2;

    {
        int i;

        fmod_simd in_low, in_high, in0_0, in0_1, in1_0, in1_1;
        fmod_simd out0, out1;
        fmod_simd trig0, trig0_0, trig0_1, trig1, trig1_0, trig1_1;
        
        fmod_simd* pout0 = (fmod_simd*)(temp0+n4); // backwards write
        fmod_simd* pout1 = (fmod_simd*)(temp0+n4); // forwards write
        fmod_simd* ptrig0 = (fmod_simd*)(trig+n4); // forwards read
        fmod_simd* ptrig1 = (fmod_simd*)(trig+n4); // backwards read
        fmod_simd* pin = (fmod_simd*)(data+n2); // backwards read

        for (i = 0; i < n4; i+=4)
        {
            pin -= 2;
            pout0--;
            ptrig1--;

            in_low = pin[0];
            in_high = pin[1];
            trig0 = *ptrig0;
            trig1 = *ptrig1;

            in0_0 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_in0_0));
            in0_1 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_in0_1));
            in1_0 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_in1_0));
            in1_1 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_in1_1));

            trig0_0 = fmod_simd_shuffle(trig0, trig0, fmod_simd_from_uint4(shuffle_trig0_0));
            trig0_1 = fmod_simd_shuffle(trig0, trig0, fmod_simd_from_uint4(shuffle_trig0_1));
            trig1_0 = fmod_simd_shuffle(trig1, trig1, fmod_simd_from_uint4(shuffle_trig1_0));
            trig1_1 = fmod_simd_shuffle(trig1, trig1, fmod_simd_from_uint4(shuffle_trig1_1));

            in0_0 = fmod_simd_mulf(in0_0, fmod_simd_from_float4(signs));
            in0_1 = fmod_simd_mulf(in0_1, trig0_1);
            out0 = fmod_simd_msubf(in0_0, trig0_0, in0_1);

            in1_1 = fmod_simd_mulf(in1_1, trig1_1);
            in1_1 = fmod_simd_mulf(in1_1, fmod_simd_from_float4(signs));
            out1 = fmod_simd_msubf(in1_0, trig1_0, in1_1);

            *pout0 = out0;
            *pout1 = out1;

            pout1++;
            ptrig0++;
        }
    }


    mdct_butterflies(trig,temp0,stages,n2);
    mdct_bitreverse(trig,bitrev,n,temp0, temp1);

    /* roatate + window */
    {
        fmod_simd* pout0 = (fmod_simd*)(data+n4); // write backwards
        fmod_simd* pout1 = (fmod_simd*)(data+n4); // write forwards
        fmod_simd* ptrig = (fmod_simd*)(trig+n2); // read forwards
        fmod_simd* pin = (fmod_simd*)temp1; //read forwards
        int i;
        fmod_simd out0, out1;
        fmod_simd trig_low, trig_high, trig0_0, trig0_1, trig1_0, trig1_1;
        fmod_simd in_low, in_high, in0_0, in0_1, in1_0, in1_1;

        for (i = 0; i < n2; i += 8)
        {
            pout0--;

            trig_low = ptrig[0];
            trig_high = ptrig[1];
            in_low = pin[0];
            in_high = pin[1];

            in0_0 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_post_1));
            in0_1 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_post_3));
            in1_0 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_post_0));
            in1_1 = fmod_simd_shuffle(in_low, in_high, fmod_simd_from_uint4(shuffle_post_2));
            
            trig0_0 = fmod_simd_shuffle(trig_low, trig_high, fmod_simd_from_uint4(shuffle_post_3));
            trig0_1 = fmod_simd_shuffle(trig_low, trig_high, fmod_simd_from_uint4(shuffle_post_1));
            trig1_0 = fmod_simd_shuffle(trig_low, trig_high, fmod_simd_from_uint4(shuffle_post_0));
            trig1_1 = fmod_simd_shuffle(trig_low, trig_high, fmod_simd_from_uint4(shuffle_post_2));

            in0_1 = fmod_simd_mulf(in0_1, trig0_1);
            out0 = fmod_simd_msubf(in0_0, trig0_0, in0_1);

            in1_1 = fmod_simd_mulf(in1_1, trig1_1);
            out1 = fmod_simd_maddf(in1_0, trig1_0, in1_1);
            out1 = fmod_simd_fneg(out1);

            *pout0 = out0;
            *pout1 = out1;

            pout1++;
            ptrig += 2;
            pin += 2;
        }
    }
}

#endif