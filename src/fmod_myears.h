/* ========================================================================================= */
/* FMOD MyEars error tracking header file. Copyright (c), Firelight Technologies Pty, Ltd. 2006-2011. */
/* ========================================================================================= */

#ifndef _FMOD_MYEARS_H
#define _FMOD_MYEARS_H

#include "fmod.h"

/*
[ENUM]
[
    [DESCRIPTION]   

    [REMARKS]

    [PLATFORMS]

    [SEE_ALSO]
]
*/
typedef enum
{
    MYEARS_OK = 0,                  /* MyEars loaded successfully */
    MYEARS_ERR_DISABLED,            /* MyEars disabled by user */
    MYEARS_ERR_OVERRIDEN,           /* MyEars disabled by application */
    MYEARS_ERR_EXPIRED,             /* MyEars profile expired */
    MYEARS_ERR_FILE_NOTFOUND,       /* Could not find/open profile data file */
    MYEARS_ERR_FILE_FORMAT,         /* Profile data file corrupt or not in correct format */
    MYEARS_ERR_SETTINGS_INVALID,    /* Settings data corrupt or invalid*/
    MYEARS_ERR_VERIFY,              /* Settings and file data mismatch */
    MYEARS_ERR_UNINITIALIZED,       /* System not initialised */
    MYEARS_ERR_SPEAKERMODE,         /* System output mode not stereo */
    MYEARS_ERR_SAMPLERATE,          /* System sample rate could not be set */
    MYEARS_ERR_MEMORY,              /* Could not allocate memory */
    MYEARS_ERR_FMOD_INTERNAL,       /* Internal error */
	MYEARS_ERR_NOTSUPPORTED         /* MyEars not supported on this platform */
} MYEARS_ERROR_CODE;

#ifdef __cplusplus
extern "C" 
{
#endif

/*
[
	[DESCRIPTION]

	[PARAMETERS]

	[RETURN_VALUE]

	[REMARKS]

    [PLATFORMS]

	[SEE_ALSO]
]
*/
MYEARS_ERROR_CODE F_API FMOD_MyEars_GetError();

#ifdef __cplusplus
}
#endif

#endif // _FMOD_MYEARS_H
