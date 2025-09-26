/* SCE CONFIDENTIAL
PSP2 Programmer Tool Runtime Library Release 00.945.040
* Copyright(C) 2010 Sony Computer Entertainment Inc.
* All Rights Reserved
*/

#ifndef	_SCE_VAGCONV2_H_
#define	_SCE_VAGCONV2_H_
/*
	define(s)
*/
/* conversion mode */
#define	SCE_VAG_CONVMODE_BC			(0)
#define	SCE_VAG_CONVMODE_STD		(1)
#define	SCE_VAG_CONVMODE_HARD		(2)
#define	SCE_VAG_CONVMODE_SOFT		(3)
#define	SCE_VAG_CONVMODE_NOPREDICT	(4)

/* block attribute */
#define	SCE_VAG_BLKATR_1SHOT		(0)
#define	SCE_VAG_BLKATR_1SHOTEND		(1)
#define	SCE_VAG_BLKATR_LOOPSTART	(2)
#define	SCE_VAG_BLKATR_LOOPBODY		(3)
#define	SCE_VAG_BLKATR_LOOPEND		(4)

/* block size */
#define	SCE_VAG_BLOCKSIZE			(28)

#define	DLLEXP_VOID	extern "C" __declspec(dllexport) void  __stdcall
/*
	function(s)
*/

DLLEXP_VOID sceVagConvertInit( short conversion_mode );
DLLEXP_VOID sceVagConvert( short x[], short y[], short block_attribute );
DLLEXP_VOID sceVagConvertFin( short y[] );

#endif	/* _SCE_VAGCONV2_H_ */
