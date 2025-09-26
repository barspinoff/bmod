/*
    fmod_winsock_errors.h - Winsock error code strings
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_WINSOCK_ERRORS_H__
#define __FMOD_WINSOCK_ERRORS_H__

#if defined(PLATFORM_WINDOWS) && defined(DEBUG)

#define FMOD_WINSOCK_ERROR(x) FMOD_Winsock_Error(x)
char *FMOD_Winsock_Error(int error_code);

#else

#define FMOD_WINSOCK_ERROR(x) ""

#endif

#endif
