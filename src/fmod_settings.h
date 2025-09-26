#ifndef _FMOD_SETTINGS_H
#define _FMOD_SETTINGS_H

/*
    PLATFORM SPECIFICATION DEFINES
    Careful with order!
    PLATFORM_WINDOWS has to come after _XENON and _WIN64 because they all define WIN32.
    PLATFORM_3DS, PLATFORM_NGP and PLATFORM_WIIU have to come before WIN32 to avoid IntelliSense conflicts
    PLATFORM_LINUX has to come after __ANDROID__ because they both define __linux__
*/

#if defined(WINAPI_FAMILY)
#include <winapifamily.h>
#endif

#if defined(NN_PLATFORM_CTR)

    #define PLATFORM_3DS
	#define PLATFORM_ENDIAN_LITTLE
	#define PLATFORM_32BIT

#elif defined(CAFE)

    #define PLATFORM_WIIU
    #define PLATFORM_ENDIAN_BIG
    #define PLATFORM_32BIT

#elif defined(SN_TARGET_PSP2)

    #define PLATFORM_NGP
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_32BIT

#elif defined(_XENON)

    #include <xdk.h>    /* For _XDK_VER */

    #define PLATFORM_XENON
    #define PLATFORM_ENDIAN_BIG
    #define PLATFORM_32BIT
    
#elif defined(_DURANGO)

    #define PLATFORM_DURANGO
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_64BIT    

#elif defined(WINAPI_FAMILY) && (WINAPI_FAMILY==WINAPI_FAMILY_APP)

	/* Windows Store App */
    #define PLATFORM_WINDOWS 
	#define PLATFORM_WINDOWSRT
	#define PLATFORM_ENDIAN_LITTLE

	#ifdef _M_ARM
		#define PLATFORM_ARM
	#else

	    #if defined(_WIN64)
		    #define PLATFORM_X64
        #else
		    #define PLATFORM_X32
        #endif
	#endif

	#if defined(_WIN64)
		#define PLATFORM_WINDOWS64
		#define PLATFORM_64BIT
	#else
		#define PLATFORM_32BIT
	#endif

#elif defined(WINAPI_FAMILY) && (WINAPI_FAMILY==WINAPI_FAMILY_PHONE_APP)
	#define PLATFORM_WINDOWSPHONE
	#define PLATFORM_ENDIAN_LITTLE

	#ifdef _M_ARM
		#define PLATFORM_ARM
	#else
		#define PLATFORM_X86
	#endif

	#define PLATFORM_32BIT

#elif defined(_WIN64)

    #define PLATFORM_WINDOWS 
    #define PLATFORM_WINDOWS64
    #define PLATFORM_64BIT
    #define PLATFORM_ENDIAN_LITTLE
	#define PLATFORM_X64

#elif defined(_WIN32) || defined(WIN32) || defined(_WINDOWS)

    #define PLATFORM_WINDOWS
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_32BIT
	#define PLATFORM_X86

    /*#define PLATFORM_WINDOWS_PS3MODE*/      /* Emulation of PS3 (uses alternate mixer) */
    /*#define FMOD_SUPPORT_HARDWAREXM*/       /* Emulation of PSP hardware xm support (uses dsound buffers) */

#elif defined(__ANDROID__)

    #define PLATFORM_ANDROID
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_32BIT

#elif defined(__linux__)

    #define PLATFORM_LINUX
    #define PLATFORM_ENDIAN_LITTLE

    #if defined(__amd64__)
        #define PLATFORM_LINUX64
        #define PLATFORM_64BIT
    #else
        #define PLATFORM_32BIT
    #endif

#elif defined(__QNX__)

    #define PLATFORM_BLACKBERRY
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_32BIT

#elif defined(__iphone__)

    #define PLATFORM_IPHONE
    #define PLATFORM_ENDIAN_LITTLE

    #if defined(__LP64__)
        #define PLATFORM_64BIT
    #else
        #define PLATFORM_32BIT
    #endif

    #if defined(__arm__)
        #define PLATFORM_IPHONE_DEVICE
    #else
        #define PLATFORM_IPHONE_SIMULATOR
    #endif

#elif defined(__MACH__)

    #define PLATFORM_MAC   
    
    #if defined(__LP64__)
        #define PLATFORM_64BIT
    #else
        #define PLATFORM_32BIT
    #endif

    #if defined(__LITTLE_ENDIAN__)
        #define PLATFORM_MAC_INTEL
        #define PLATFORM_ENDIAN_LITTLE
    #else
        #define PLATFORM_MAC_PPC
        #define PLATFORM_ENDIAN_BIG
    #endif
    
#elif defined(__psp__)

    #define PLATFORM_PSP
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_32BIT

#elif defined(SN_TARGET_PS3) || defined(SN_TARGET_PS3_SPU) || defined(_PS3)

    #define PLATFORM_PS3
    #define PLATFORM_ENDIAN_BIG
    #define PLATFORM_32BIT

    #ifdef SN_TARGET_PS3
        #define PLATFORM_PS3_PPU
    #endif

    #ifdef SN_TARGET_PS3_SPU
        #define PLATFORM_PS3_SPU

        #ifdef SPU_DECODE
            #define PLATFORM_PS3_SPU_STREAMDECODE
        #endif
    #endif

#elif defined(GEKKO) && defined(_REVOLUTION)

	#define PLATFORM_WII
	#define PLATFORM_ENDIAN_BIG
	#define PLATFORM_32BIT

#elif defined(__native_client__)

	#define PLATFORM_NATIVE_CLIENT
	#define PLATFORM_ENDIAN_LITTLE
	
	#if defined(__x86_64__)
		#define PLATFORM_64BIT
	#else
		#define PLATFORM_32BIT
	#endif

#elif defined(__ORBIS__)

    #define PLATFORM_ORBIS
    #define PLATFORM_ENDIAN_LITTLE
    #define PLATFORM_64BIT
    
#else

    #error Please define a platform type.

#endif

#if defined(_DEBUG) && !defined(DEBUG)
    #define DEBUG 1
#endif

#if !defined(PLATFORM_ENDIAN_LITTLE) && !defined(PLATFORM_ENDIAN_BIG)
#error Please specify platform endianess
#endif

#if !defined(PLATFORM_32BIT) && !defined(PLATFORM_64BIT)
#error Please specify platform native integer size
#endif


/*
    PLATFORM INDEPENDENT SETTINGS
    Comment out or undef features you dont wish to include in the FMOD build.
*/

/*
    File formats
*/
#define FMOD_SUPPORT_AIFF
//#define FMOD_SUPPORT_CDDA
#define FMOD_SUPPORT_DLS
#define FMOD_SUPPORT_FLAC
#define FMOD_SUPPORT_FSB
#define FMOD_SUPPORT_FSB5
#define FMOD_SUPPORT_FSB_VORBIS
#define FMOD_SUPPORT_IMAADPCM
#define FMOD_SUPPORT_IT
#define FMOD_SUPPORT_MIDI
#define FMOD_SUPPORT_MOD
#define FMOD_SUPPORT_MPEG           /* Build settings may undef for PS3. Check PLATFORM_PS3 section */
#define FMOD_SUPPORT_MPEG_LAYER2    /* Build settings may undef for PS3. Check PLATFORM_PS3 section */
#define FMOD_SUPPORT_MPEG_LAYER3    /* Build settings may undef for PS3. Check PLATFORM_PS3 section */
#define FMOD_SUPPORT_CELT           /* Build settings may undef for PS3. Check PLATFORM_PS3 section */
#define FMOD_SUPPORT_OGGVORBIS
#define FMOD_SUPPORT_PLAYLIST
#define FMOD_SUPPORT_RAW
#define FMOD_SUPPORT_S3M
#define FMOD_SUPPORT_TAGS
#define FMOD_SUPPORT_USERCODEC
#define FMOD_SUPPORT_XM
#define FMOD_SUPPORT_WAV
#define FMOD_SUPPORT_VAG

/*
    Miscellaneous
*/
#define FMOD_SUPPORT_SOFTWARE
#define FMOD_SUPPORT_GEOMETRY
#ifdef FMOD_SUPPORT_GEOMETRY
# define FMOD_SUPPORT_GEOMETRY_THREADED
#endif
#define FMOD_SUPPORT_REVERB
#define FMOD_SUPPORT_RECORDING
#define FMOD_SUPPORT_3DSOUND
#define FMOD_SUPPORT_GETSPECTRUM
#define FMOD_SUPPORT_MEMORYMANAGEMENT       /* Advice is to leave this on unless you really know why you want to remove this */
#define FMOD_SUPPORT_DLMALLOC               /* Use Doug lea's memory manager instead of our own. */
#define FMOD_SUPPORT_MEMORYTRACKER          /* Support memory tracking in debug/logging builds */
#define FMOD_SUPPORT_NET
#define FMOD_SUPPORT_FILE
#define FMOD_SUPPORT_WAVWRITER
#define FMOD_SUPPORT_WAVWRITER_NRT
#define FMOD_SUPPORT_NOSOUND
#define FMOD_SUPPORT_NOSOUND_NRT
#define FMOD_SUPPORT_NONBLOCKING
#define FMOD_SUPPORT_STREAMING
#define FMOD_SUPPORT_SENTENCING
#define FMOD_SUPPORT_DLLS
#define FMOD_SUPPORT_PCM8
#define FMOD_SUPPORT_PCM16
#define FMOD_SUPPORT_PCM24
#define FMOD_SUPPORT_PCM32
#define FMOD_SUPPORT_PCMFLOAT
#define FMOD_SUPPORT_NONBLOCKSETPOS
#define FMOD_SUPPORT_DOWNMIXING 

#if defined(DEBUG)
    #define FMOD_SUPPORT_RTTI
#endif

#define FMOD_SUPPORT_PROFILE
#ifdef FMOD_SUPPORT_PROFILE
    #define FMOD_SUPPORT_PROFILE_DSP
    #define FMOD_SUPPORT_PROFILE_DSP_VOLUMELEVELS
    #define FMOD_SUPPORT_PROFILE_CPU
    #define FMOD_SUPPORT_PROFILE_CHANNEL
    #define FMOD_SUPPORT_PROFILE_CODEC
#endif

#define FMOD_SUPPORT_SPEAKERMODE_RAW
#define FMOD_SUPPORT_SPEAKERMODE_MONO
#define FMOD_SUPPORT_SPEAKERMODE_STEREO
#define FMOD_SUPPORT_SPEAKERMODE_QUAD
#define FMOD_SUPPORT_SPEAKERMODE_SURROUND
#define FMOD_SUPPORT_SPEAKERMODE_5POINT1
#define FMOD_SUPPORT_SPEAKERMODE_7POINT1
#define FMOD_SUPPORT_SPEAKERMODE_PROLOGIC

/*
    DSP effects and features
*/
#ifdef FMOD_SUPPORT_SOFTWARE
    #define FMOD_SUPPORT_OSCILLATOR
    #define FMOD_SUPPORT_LOWPASS
    #define FMOD_SUPPORT_LOWPASS2
    #define FMOD_SUPPORT_LOWPASS_SIMPLE
    #define FMOD_SUPPORT_HIGHPASS
    #define FMOD_SUPPORT_HIGHPASS_SIMPLE
    #define FMOD_SUPPORT_ECHO
    #define FMOD_SUPPORT_DELAY
    #define FMOD_SUPPORT_FLANGE
    #define FMOD_SUPPORT_TREMOLO
    #define FMOD_SUPPORT_DISTORTION
    #define FMOD_SUPPORT_NORMALIZE
    #define FMOD_SUPPORT_PARAMEQ
    #define FMOD_SUPPORT_PITCHSHIFT
    #define FMOD_SUPPORT_CHORUS
    #define FMOD_SUPPORT_ITECHO
    #define FMOD_SUPPORT_COMPRESSOR
    #define FMOD_SUPPORT_SFXREVERB   
    #define FMOD_SUPPORT_RESAMPLER_NOINTERP
    #define FMOD_SUPPORT_RESAMPLER_LINEAR
    #define FMOD_SUPPORT_RESAMPLER_CUBIC
    #define FMOD_SUPPORT_RESAMPLER_SPLINE
    #define FMOD_SUPPORT_DSPCODEC
    #define FMOD_SUPPORT_MULTIREVERB
    #define FMOD_SUPPORT_FFT
#else
    #undef FMOD_SUPPORT_GETSPECTRUM
    #undef FMOD_SUPPORT_MOD
    #undef FMOD_SUPPORT_XM
    #undef FMOD_SUPPORT_IT
    #undef FMOD_SUPPORT_S3M
    #undef FMOD_SUPPORT_MIDI
    #undef FMOD_SUPPORT_DOWNMIXING
#endif

/*
    Event system features
*/
//#define FMOD_EVENT_STRIPPED   // Define this to strip out _all_ extraneous features in the event system
#ifndef __FMOD_EVENT_TOOL
  #ifndef FMOD_EVENT_STRIPPED
    #define FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
    #define FMOD_EVENT_SUPPORT_REVERB_LEVEL
    #define FMOD_EVENT_SUPPORT_FADE
    #define FMOD_EVENT_SUPPORT_TIME_OFFSET
    #define FMOD_EVENT_SUPPORT_STEALPRIORITY
    #define FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
    #define FMOD_EVENT_SUPPORT_CONES
    #define FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
    #define FMOD_EVENT_SUPPORT_OCCLUSION
    #define FMOD_EVENT_SUPPORT_DISTANCE_FILTER
    #define FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
    #define FMOD_EVENT_SUPPORT_PAN_LEVEL
    #define FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
    #define FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
    #define FMOD_EVENT_SUPPORT_MUSICSYSTEM
    #define FMOD_EVENT_SUPPORT_DSPCLOCKSTART
  #endif
#else
  /*
      Don't touch these. FMOD Designer needs them set like this
  */
  #define FMOD_EVENT_SUPPORT_SPAWN_INTENSITY
  #define FMOD_EVENT_SUPPORT_REVERB_LEVEL
  #define FMOD_EVENT_SUPPORT_FADE
  #define FMOD_EVENT_SUPPORT_TIME_OFFSET
  #define FMOD_EVENT_SUPPORT_STEALPRIORITY
  #define FMOD_EVENT_SUPPORT_POSITION_RANDOMISATION
  #define FMOD_EVENT_SUPPORT_CONES
  #define FMOD_EVENT_SUPPORT_DOPPLER_FACTOR
  #define FMOD_EVENT_SUPPORT_OCCLUSION
  #define FMOD_EVENT_SUPPORT_DISTANCE_FILTER
  #define FMOD_EVENT_SUPPORT_SPEAKER_SPREAD
  #define FMOD_EVENT_SUPPORT_PAN_LEVEL
  #define FMOD_EVENT_SUPPORT_PITCH_RANDOMISATION
  #define FMOD_EVENT_SUPPORT_VOLUME_RANDOMISATION
  #define FMOD_EVENT_SUPPORT_MUSICSYSTEM
#endif

/* 
    FSBank features
*/
#if defined(__FSBANK_LIB) || defined(__FSBANK_DLL)
    #undef FMOD_SUPPORT_MEMORYTRACKER
#endif


/*
    DEBUG SETTINGS
*/
#if defined(DEBUG) && !defined(PLATFORM_PS3_SPU)  && !defined(FMOD_DEBUG)
    #define FMOD_DEBUG      /* Enabling this writes output to FMOD.log or client program.  See system_debug.c. */
#endif


/*
    PLATFORM DEPENDENT SETTINGS 
*/
#if defined(PLATFORM_WINDOWSRT)

    #define FMOD_SUPPORT_WASAPI
    #define FMOD_SUPPORT_PRAGMAPACK
	#define FMOD_SUPPORT_MEDIA_FOUNDATION

	#ifdef PLATFORM_ARM
		#define FMOD_SUPPORT_SIMD
		#define FMOD_SUPPORT_NEON
	#endif

	#undef FMOD_SUPPORT_CDDA
#elif defined(PLATFORM_WINDOWSPHONE)

    #define FMOD_SUPPORT_WASAPI
    #define FMOD_SUPPORT_PRAGMAPACK

    #ifdef PLATFORM_ARM
		#define FMOD_SUPPORT_SIMD
		#define FMOD_SUPPORT_NEON
	#endif

	#undef FMOD_SUPPORT_CDDA

#elif defined(PLATFORM_WINDOWS64)

    #define FMOD_SUPPORT_WASAPI
    #define FMOD_SUPPORT_DSOUND
    #define FMOD_SUPPORT_WINMM
    #define FMOD_SUPPORT_ASIO             /* Asio support */
    // #define FMOD_SUPPORT_ASF
    #define FMOD_SUPPORT_PRAGMAPACK
	#define FMOD_SUPPORT_MS_ACM /* Use windows audio compression manager for decoding WAV */

    // @SH_CODE: why not?
    #define FMOD_SUPPORT_VSTPLUGIN
    #define FMOD_SUPPORT_WINAMPPLUGIN
    #define FMOD_SUPPORT_LADSPA
    
    #ifdef FMOD_SUPPORT_DOWNMIXING
        #define FMOD_SUPPORT_MYEARS
        #define FMOD_SUPPORT_SRSCIRCLESURROUND
        #define FMOD_SUPPORT_DOLBY_PL2
    #endif

#elif defined(PLATFORM_WINDOWS)

    #define FMOD_SUPPORT_WASAPI
    #define FMOD_SUPPORT_DSOUND
    #define FMOD_SUPPORT_WINMM
    #define FMOD_SUPPORT_ASIO             /* Asio support */
    #define FMOD_SUPPORT_VSTPLUGIN
    #define FMOD_SUPPORT_WINAMPPLUGIN
    #define FMOD_SUPPORT_LADSPA
    #define FMOD_SUPPORT_ASF    
    #define FMOD_SUPPORT_PRAGMAPACK
    #define FMOD_SUPPORT_SIMD
    #define FMOD_SUPPORT_MPEG_SIMD
	#define FMOD_SUPPORT_MS_ACM	/* Use windows audio compression manager for decoding WAV */

    #ifdef FMOD_SUPPORT_DOWNMIXING
        #define FMOD_SUPPORT_MYEARS
        #define FMOD_SUPPORT_SRSCIRCLESURROUND
        #define FMOD_SUPPORT_DOLBY_PL2
    #endif

    #ifdef PLATFORM_WINDOWS_PS3MODE
        #define FMOD_SUPPORT_RAWCODEC
        #define FMOD_SUPPORT_MIXER_NONRECURSIVE
        #undef FMOD_SUPPORT_PITCHSHIFT
        #undef FMOD_SUPPORT_FLAC
        #undef FMOD_SUPPORT_RECORDING
        #undef FMOD_SUPPORT_RTTI
        #undef FMOD_SUPPORT_DLS
        #undef FMOD_SUPPORT_IT
        #undef FMOD_SUPPORT_MIDI
        #undef FMOD_SUPPORT_MOD
        #undef FMOD_SUPPORT_S3M
        #undef FMOD_SUPPORT_XM
        #undef FMOD_SUPPORT_WASAPI
    #endif

#elif defined(PLATFORM_LINUX64)

    #define FMOD_SUPPORT_OSS
    #define FMOD_SUPPORT_ALSA
    #define FMOD_SUPPORT_ESD
    #define FMOD_SUPPORT_PULSEAUDIO
    #undef FMOD_SUPPORT_FSB_VORBIS

#elif defined(PLATFORM_LINUX)

    #define FMOD_SUPPORT_OSS
    #define FMOD_SUPPORT_ALSA
    #define FMOD_SUPPORT_ESD
    #define FMOD_SUPPORT_PULSEAUDIO
    #define FMOD_SUPPORT_SIMD
    #undef FMOD_SUPPORT_FSB_VORBIS

#elif defined(PLATFORM_BLACKBERRY)

    #define FMOD_SUPPORT_ASOUND

	#undef FMOD_SUPPORT_VAG
    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_DLLS
	#undef FMOD_SUPPORT_RECORDING
    #undef FMOD_SUPPORT_RTTI
    #undef FMOD_SUPPORT_FSB_VORBIS

#elif defined(PLATFORM_XENON)

    #define FMOD_SUPPORT_CMIXER           /* Use C Mixers */
    #define FMOD_SUPPORT_SIMD
    #define FMOD_SUPPORT_PRAGMAPACK
    #define FMOD_SUPPORT_XMA
    #define FMOD_SUPPORT_XMA_NEWHAL
    #define FMOD_SUPPORT_XWMA
    #ifdef  FMOD_SUPPORT_SIMD
	    #define FMOD_SUPPORT_MPEG_SIMD        /* SIMD based decoding */
    #endif

	#define FMOD_CELT_OPTIMISATIONS
	#ifdef FMOD_SUPPORT_SIMD
		#define FMOD_CELT_OPTIMISATIONS_SIMD
	#endif

    #undef FMOD_SUPPORT_CDDA

#elif defined(PLATFORM_DURANGO)

    #define FMOD_SUPPORT_PRAGMAPACK
    #define FMOD_SUPPORT_XAUDIO
    #define FMOD_SUPPORT_WASAPI
    #define FMOD_SUPPORT_ACP
    #define FMOD_SUPPORT_ACPXMA

    #undef FMOD_SUPPORT_CDDA        /* No SDK support for CDDA */
    #undef FMOD_SUPPORT_RECORDING   /* No SDK support for device enumeration */
    #undef FMOD_SUPPORT_DLLS        /* No SDK support for loading DLLs */

#elif defined(PLATFORM_PS3)

    #define FMOD_SUPPORT_SPURS            /* Support SPURS */
    #define FMOD_SUPPORT_SIMD
    #define FMOD_SUPPORT_RAWCODEC

    #undef FMOD_SUPPORT_FLAC
    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_WAVWRITER
    #undef FMOD_SUPPORT_WAVWRITER_NRT
    #undef FMOD_SUPPORT_RTTI
    #undef FMOD_SUPPORT_DLLS

    #ifdef FMOD_PS3_CELT
        #undef FMOD_SUPPORT_FSB_VORBIS
        #undef FMOD_SUPPORT_MPEG           
        #undef FMOD_SUPPORT_MPEG_LAYER2    
        #undef FMOD_SUPPORT_MPEG_LAYER3
    #elif FMOD_PS3_VORBIS
        #undef FMOD_SUPPORT_CELT
        #undef FMOD_SUPPORT_MPEG           
        #undef FMOD_SUPPORT_MPEG_LAYER2    
        #undef FMOD_SUPPORT_MPEG_LAYER3
    #else
        #undef FMOD_SUPPORT_CELT
        #undef FMOD_SUPPORT_FSB_VORBIS   

        #define FMOD_SUPPORT_MPEG_SONYDECODER
        #ifdef FMOD_SUPPORT_MPEG_SONYDECODER
            #undef FMOD_SUPPORT_MPEG_LAYER2
        #endif
    #endif

    /*
        DSP effects and features
    */
    #undef FMOD_SUPPORT_RESAMPLER_NOINTERP
    #undef FMOD_SUPPORT_RESAMPLER_CUBIC
    #undef FMOD_SUPPORT_RESAMPLER_SPLINE

    #define FMOD_SUPPORT_MPEG_SPU    /* SPU based mpeg decoding */

    #ifdef PLATFORM_PS3_SPU
        #define FMOD_SUPPORT_MIXER_NONRECURSIVE

        #define FMOD_SUPPORT_SIMD
        #define FMOD_SUPPORT_MPEG_SIMD

        #undef FMOD_SUPPORT_PCM8
        #undef FMOD_SUPPORT_PCM24
        #undef FMOD_SUPPORT_PCM32

        #undef FMOD_SUPPORT_SPEAKERMODE_RAW
        #undef FMOD_SUPPORT_SPEAKERMODE_MONO
        #undef FMOD_SUPPORT_SPEAKERMODE_STEREO
        #undef FMOD_SUPPORT_SPEAKERMODE_QUAD
        #undef FMOD_SUPPORT_SPEAKERMODE_SURROUND
        #undef FMOD_SUPPORT_SPEAKERMODE_5POINT1
        #undef FMOD_SUPPORT_SPEAKERMODE_PROLOGIC

        #undef FMOD_SUPPORT_MPEG_SPU   /* It is supported, just we don't want to build ppu code on spu */

		#ifdef FMOD_PS3_CELT

			#define FMOD_CELT_OPTIMISATIONS
			#define FMOD_CELT_OPTIMISATIONS_SIMD
		#endif

        #ifdef FMOD_PS3_VORBIS
			#define FMOD_VORBIS_OPTIMISATIONS
		#endif

        /*
            Miscellaneous
        */
        #undef FMOD_SUPPORT_GEOMETRY
        #undef FMOD_SUPPORT_GEOMETRY_THREADED
        #undef FMOD_SUPPORT_RECORDING
        #undef FMOD_SUPPORT_3DSOUND
        #undef FMOD_SUPPORT_GETSPECTRUM
        #undef FMOD_SUPPORT_MEMORYMANAGEMENT
        #undef FMOD_SUPPORT_NET
        #undef FMOD_SUPPORT_PROFILE
        #undef FMOD_SUPPORT_FILE
        #undef FMOD_SUPPORT_WAVWRITER
        #undef FMOD_SUPPORT_WAVWRITER_NRT
        #undef FMOD_SUPPORT_NOSOUND
        #undef FMOD_SUPPORT_NOSOUND_NRT
        #undef FMOD_SUPPORT_NONBLOCKING
        #undef FMOD_SUPPORT_FFT
    #endif

#elif defined(PLATFORM_IPHONE)
    
    #if defined(PLATFORM_IPHONE_DEVICE) && defined(PLATFORM_32BIT)
        #define FMOD_SUPPORT_SIMD
        #define FMOD_SUPPORT_NEON
    #endif
    
    #define FMOD_SUPPORT_PRAGMAPACK    
    #define FMOD_SUPPORT_AUDIOQUEUE

    #undef FMOD_SUPPORT_CDDA    /* No CD drive */
    #undef FMOD_SUPPORT_DLLS    /* Not allowed by Apple policy */

#elif defined(PLATFORM_MAC)

    #define FMOD_SUPPORT_COREAUDIO
    #define FMOD_SUPPORT_VSTPLUGIN   
    #define FMOD_SUPPORT_PRAGMAPACK

	#undef FMOD_SUPPORT_VAG

#elif defined (PLATFORM_WII)

    #pragma old_friend_lookup on 

    #define FMOD_SUPPORT_SIMD

    #define FMOD_SUPPORT_GCADPCM          /* Wii ADPCM format */
    #define FMOD_SUPPORT_PRAGMAPACK

	#define FMOD_SUPPORT_GCADPCM_DSP	  /* Wii ADPCM DSP file format */

    #ifdef FMOD_SUPPORT_RECORDING
        #define FMOD_SUPPORT_RECORDING_PMIC
        #define FMOD_SUPPORT_RECORDING_NMIC
    #endif

    #undef  FMOD_SUPPORT_NET
    #undef  FMOD_SUPPORT_PROFILE
    #undef  FMOD_SUPPORT_CDDA
    #undef  FMOD_SUPPORT_FLAC
    #undef  FMOD_SUPPORT_VAG
    #undef  FMOD_SUPPORT_WAVWRITER
    #undef  FMOD_SUPPORT_WAVWRITER_NRT
    #undef  FMOD_SUPPORT_FSB_VORBIS

    #ifdef STRIPPED
        #undef FMOD_SUPPORT_SOFTWARE
        #undef FMOD_SUPPORT_DSPCODEC

        #undef FMOD_SUPPORT_MOD
        #undef FMOD_SUPPORT_S3M
        #undef FMOD_SUPPORT_XM
        #undef FMOD_SUPPORT_IT
        #undef FMOD_SUPPORT_MIDI
        #undef FMOD_SUPPORT_WAV
        #undef FMOD_SUPPORT_MPEG
        #undef FMOD_SUPPORT_OGGVORBIS
        #undef FMOD_SUPPORT_DLS
        #undef FMOD_SUPPORT_IMAADPCM
        #undef FMOD_SUPPORT_PLAYLIST
        #undef FMOD_SUPPORT_RAW
        #undef FMOD_SUPPORT_TAGS

        #undef FMOD_SUPPORT_OSCILLATOR
        #undef FMOD_SUPPORT_LOWPASS
        #undef FMOD_SUPPORT_LOWPASS2
        #undef FMOD_SUPPORT_LOWPASS_SIMPLE
        #undef FMOD_SUPPORT_HIGHPASS
        #undef FMOD_SUPPORT_HIGHPASS_SIMPLE
        #undef FMOD_SUPPORT_ECHO
        #undef FMOD_SUPPORT_DELAY
        #undef FMOD_SUPPORT_FLANGE
        #undef FMOD_SUPPORT_TREMOLO
        #undef FMOD_SUPPORT_DISTORTION
        #undef FMOD_SUPPORT_NORMALIZE
        #undef FMOD_SUPPORT_PARAMEQ
        #undef FMOD_SUPPORT_PITCHSHIFT
        #undef FMOD_SUPPORT_CHORUS
        #undef FMOD_SUPPORT_ITECHO
        #undef FMOD_SUPPORT_COMPRESSOR
        #undef FMOD_SUPPORT_GEOMETRY
        #undef FMOD_SUPPORT_GEOMETRY_THREADED
        #undef FMOD_SUPPORT_GETSPECTRUM
        #undef FMOD_SUPPORT_DOLBYHEADPHONES
        #undef FMOD_SUPPORT_SFXREVERB
        #undef FMOD_SUPPORT_MULTIREVERB
        #undef FMOD_SUPPORT_FFT
    #endif

    #undef FMOD_SUPPORT_CELT

#elif defined(PLATFORM_PSP)

    #define FMOD_SUPPORT_AT3
    #define FMOD_SUPPORT_MPEGPSP
    #define FMOD_SUPPORT_HARDWAREXM

    #define FMOD_SUPPORT_SIMD

    #undef FMOD_SUPPORT_DLLS
    #undef FMOD_SUPPORT_RTTI

    #undef FMOD_SUPPORT_AIFF
    #undef FMOD_SUPPORT_RECORDING
    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_NET
    #undef FMOD_SUPPORT_PROFILE
    #undef FMOD_SUPPORT_FLAC
    #undef FMOD_SUPPORT_TAGS
    #undef FMOD_SUPPORT_MPEG
    #undef FMOD_SUPPORT_WAVWRITER
    #undef FMOD_SUPPORT_WAVWRITER_NRT
    #undef FMOD_SUPPORT_NOSOUND
    #undef FMOD_SUPPORT_NOSOUND_NRT
    #undef FMOD_SUPPORT_FSB_VORBIS
    
    #undef FMOD_SUPPORT_RESAMPLER_CUBIC
    #undef FMOD_SUPPORT_RESAMPLER_SPLINE
    #undef FMOD_SUPPORT_SFXREVERB
    #undef FMOD_SUPPORT_MULTIREVERB

    #ifdef STRIPPED
        #undef FMOD_SUPPORT_SOFTWARE
        #undef FMOD_SUPPORT_DSPCODEC

        #undef FMOD_SUPPORT_MOD
        #undef FMOD_SUPPORT_S3M
        #undef FMOD_SUPPORT_XM
        #undef FMOD_SUPPORT_IT
        #undef FMOD_SUPPORT_MIDI
        #undef FMOD_SUPPORT_WAV
        #undef FMOD_SUPPORT_MPEG
        #undef FMOD_SUPPORT_OGGVORBIS
        #undef FMOD_SUPPORT_DLS
        #undef FMOD_SUPPORT_IMAADPCM
        #undef FMOD_SUPPORT_PLAYLIST
        #undef FMOD_SUPPORT_RAW
        #undef FMOD_SUPPORT_TAGS

        #undef FMOD_SUPPORT_OSCILLATOR
        #undef FMOD_SUPPORT_LOWPASS
        #undef FMOD_SUPPORT_LOWPASS2
        #undef FMOD_SUPPORT_LOWPASS_SIMPLE
        #undef FMOD_SUPPORT_HIGHPASS
        #undef FMOD_SUPPORT_HIGHPASS_SIMPLE
        #undef FMOD_SUPPORT_ECHO
        #undef FMOD_SUPPORT_DELAY
        #undef FMOD_SUPPORT_FLANGE
        #undef FMOD_SUPPORT_TREMOLO
        #undef FMOD_SUPPORT_DISTORTION
        #undef FMOD_SUPPORT_NORMALIZE
        #undef FMOD_SUPPORT_PARAMEQ
        #undef FMOD_SUPPORT_PITCHSHIFT
        #undef FMOD_SUPPORT_CHORUS
        #undef FMOD_SUPPORT_ITECHO
        #undef FMOD_SUPPORT_COMPRESSOR
        #undef FMOD_SUPPORT_SFXREVERB
        #undef FMOD_SUPPORT_GEOMETRY
        #undef FMOD_SUPPORT_GEOMETRY_THREADED
        #undef FMOD_SUPPORT_GETSPECTRUM
        #undef FMOD_SUPPORT_DOLBYHEADPHONES
        #undef FMOD_SUPPORT_FFT
    #endif

    #ifdef FMOD_SUPPORT_MPEGPSP
        #define FMOD_SUPPORT_TAGS
    #endif

    #ifdef FMOD_SUPPORT_MPEGPSP
        #define FMOD_SUPPORT_TAGS
    #endif

    #ifdef CODEWARRIOR
        #define FMOD_SUPPORT_PRAGMAPACK
    #endif

    #undef FMOD_SUPPORT_CELT

#elif defined(PLATFORM_ANDROID)

    #define FMOD_SUPPORT_SIMD

    #ifndef ARCH_X86
        #define FMOD_SUPPORT_VFP

        #ifdef ARCH_ARMEABIV7A
            #define FMOD_SUPPORT_NEON
        #endif
    #endif

    #define FMOD_SUPPORT_AUDIOTRACK
    #define FMOD_SUPPORT_OPENSL
    #ifdef FMOD_SUPPORT_DOWNMIXING
        #define FMOD_SUPPORT_DOLBY_PL2
    #endif    

    #undef FMOD_SUPPORT_DLLS
    #undef FMOD_SUPPORT_RTTI
	#undef FMOD_SUPPORT_VAG
    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_CELT

#elif defined(PLATFORM_3DS)

    #define FMOD_SUPPORT_SIMD
    #define FMOD_SUPPORT_GCADPCM
    #define FMOD_SUPPORT_BCWAV

    #undef FMOD_SUPPORT_NET
    #undef FMOD_SUPPORT_DLLS
    #undef FMOD_SUPPORT_RECORDING
    #undef FMOD_SUPPORT_PROFILE
    #undef FMOD_SUPPORT_RESAMPLER_CUBIC
    #undef FMOD_SUPPORT_RESAMPLER_SPLINE
    #undef FMOD_SUPPORT_RTTI

    #undef FMOD_SUPPORT_AIFF
    #undef FMOD_SUPPORT_VAG
    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_FLAC
    #undef FMOD_SUPPORT_OGGVORBIS
    #undef FMOD_SUPPORT_CELT
    #undef FMOD_SUPPORT_WAVWRITER
    #undef FMOD_SUPPORT_WAVWRITER_NRT
    #undef FMOD_SUPPORT_NOSOUND
    #undef FMOD_SUPPORT_NOSOUND_NRT
    #undef FMOD_SUPPORT_FSB_VORBIS
    
   #ifdef STRIPPED
        #undef FMOD_SUPPORT_SOFTWARE
        #undef FMOD_SUPPORT_DSPCODEC

        #undef FMOD_SUPPORT_MOD
        #undef FMOD_SUPPORT_S3M
        #undef FMOD_SUPPORT_XM
        #undef FMOD_SUPPORT_IT
        #undef FMOD_SUPPORT_MIDI
        #undef FMOD_SUPPORT_WAV
        #undef FMOD_SUPPORT_MPEG
        #undef FMOD_SUPPORT_DLS
        #undef FMOD_SUPPORT_IMAADPCM
        #undef FMOD_SUPPORT_PLAYLIST
        #undef FMOD_SUPPORT_RAW
        #undef FMOD_SUPPORT_TAGS

        #undef FMOD_SUPPORT_OSCILLATOR
        #undef FMOD_SUPPORT_LOWPASS
        #undef FMOD_SUPPORT_LOWPASS2
        #undef FMOD_SUPPORT_LOWPASS_SIMPLE
        #undef FMOD_SUPPORT_HIGHPASS
        #undef FMOD_SUPPORT_HIGHPASS_SIMPLE
        #undef FMOD_SUPPORT_ECHO
        #undef FMOD_SUPPORT_DELAY
        #undef FMOD_SUPPORT_FLANGE
        #undef FMOD_SUPPORT_TREMOLO
        #undef FMOD_SUPPORT_DISTORTION
        #undef FMOD_SUPPORT_NORMALIZE
        #undef FMOD_SUPPORT_PARAMEQ
        #undef FMOD_SUPPORT_PITCHSHIFT
        #undef FMOD_SUPPORT_CHORUS
        #undef FMOD_SUPPORT_ITECHO
        #undef FMOD_SUPPORT_COMPRESSOR
        #undef FMOD_SUPPORT_GEOMETRY
        #undef FMOD_SUPPORT_GEOMETRY_THREADED   
        #undef FMOD_SUPPORT_GETSPECTRUM
        #undef FMOD_SUPPORT_SFXREVERB
        #undef FMOD_SUPPORT_MULTIREVERB
        #undef FMOD_SUPPORT_FFT
    #endif

#elif defined(PLATFORM_NGP)

    #ifdef DEBUG    
        //#define FMOD_SUPPORT_SULPHA
    #endif

    //#define FMOD_SUPPORT_HARDWARE_DSPS
    
    #ifdef FMOD_SUPPORT_HARDWARE_DSPS
        #define FMOD_SUPPORT_PSVITA_REVERB
    #endif

    #define FMOD_SUPPORT_SIMD
    #define FMOD_SUPPORT_NEON

    #define FMOD_SUPPORT_AT9
    #define FMOD_SUPPORT_HEVAG

    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_CELT
    #undef FMOD_SUPPORT_FLAC
    #undef FMOD_SUPPORT_FSB_VORBIS

    #undef FMOD_SUPPORT_RTTI
    #undef FMOD_SUPPORT_DLLS

#elif defined(PLATFORM_NATIVE_CLIENT)
	
    #undef FMOD_SUPPORT_RTTI
    #undef FMOD_SUPPORT_DLLS
    #undef FMOD_SUPPORT_NET
    #undef FMOD_SUPPORT_RECORDING
    #undef FMOD_SUPPORT_PROFILE

    #undef FMOD_SUPPORT_CDDA
    #undef FMOD_SUPPORT_FSB_VORBIS

#elif defined(PLATFORM_WIIU)

    #define FMOD_SUPPORT_PRAGMAPACK
    #define FMOD_SUPPORT_GCADPCM
//    #define FMOD_SUPPORT_HARDWARE_DSPS
    
    #ifdef FMOD_SUPPORT_HARDWARE_DSPS
        #define FMOD_SUPPORT_WIIU_REVERB
        #define FMOD_SUPPORT_WIIU_CHORUS
        #define FMOD_SUPPORT_WIIU_DELAY
    #endif

    #undef FMOD_SUPPORT_NET             // TODO: needs OS_Net layer implementation
    #undef FMOD_SUPPORT_RECORDING       // TODO: needs recording SDK support
    #undef FMOD_SUPPORT_PROFILE         // TODO: needs OS_Net layer implementation
    
    #undef FMOD_SUPPORT_DLLS            // Not implemented by choice (could be done as an RPL, but wouldn't get used)
    #undef FMOD_SUPPORT_CDDA            // No OS CDDA interface available
    #undef FMOD_SUPPORT_FLAC            // Doesn't compile due to missing standard C file functions
    #undef FMOD_SUPPORT_WAVWRITER       // Doesn't run due to unimplemented standard C file IO functions
    #undef FMOD_SUPPORT_WAVWRITER_NRT   // See FMOD_SUPPORT_WAVWRITER
    #undef FMOD_SUPPORT_FSB_VORBIS

#elif defined(PLATFORM_ORBIS)

    #define FMOD_SUPPORT_PRAGMAPACK
    #define FMOD_SUPPORT_SIMD

    #undef FMOD_SUPPORT_CDDA        /* No SDK support for CDDA */
    #undef FMOD_SUPPORT_RECORDING   /* No SDK support for recording */
    #undef FMOD_SUPPORT_FLAC        /* Compile error, revisit this */

    #define FMOD_SUPPORT_ACPAT9

#else
    
    #error Please set up a platform dependent settings field

#endif


/*
    STACK SIZES FOR FMOD THREADS
*/
#if defined(FMOD_SUPPORT_MPEG) || defined(FMOD_SUPPORT_CELT) || defined(FMOD_SUPPORT_FSB_VORBIS)   /* Mpeg uses about 10k in local arrays in CodecMPEG::decodeLayer3 which is hard to remove. */
    #define STREAM_STACKSIZE       (64 * 1024)
    #ifdef FMOD_DEBUG
        #define ASYNC_STACKSIZE    (80 * 1024)
    #else
        #define ASYNC_STACKSIZE    (64 * 1024)
    #endif
    #define MIXER_STACKSIZE        (48 * 1024)
#else
    #define STREAM_STACKSIZE       (16 * 1024)
    #define ASYNC_STACKSIZE        (32 * 1024)
    #define MIXER_STACKSIZE        (16 * 1024)
#endif

#if defined(PLATFORM_WII)
    #define FILE_STACKSIZE     (16 * 1024)  /* Nintendo file libraries use a lot of stack */
#else
    #define FILE_STACKSIZE     (8  * 1024)
#endif

#if defined(PLATFORM_3DS)
    #define FILE_BUFFER_STACKMEMSIZE   (2 * 1024)
#else
    #define FILE_BUFFER_STACKMEMSIZE   (16 * 1024)
#endif

#define GEOMETRY_STACKSIZE (16 * 1024)


/*
    THREAD PRIORITIES FOR FMOD THREADS
*/
#define MIXER_THREADPRIORITY    Thread::PRIORITY_CRITICAL       /* Absolutely must get through. */
#define STREAM_THREADPRIORITY   Thread::PRIORITY_VERYHIGH       /* Pretty high, stuttering may result. */
#define FILE_THREADPRIORITY     Thread::PRIORITY_HIGH           /* Above normal, otherwise it may not trigger on cooperative systems. */
#define ASYNC_THREADPRIORITY    Thread::PRIORITY_HIGH           /* Above normal, otherwise it may not trigger on cooperative systems. */
#define GEOMETRY_THREADPRIORITY Thread::PRIORITY_LOW            /* Low priority background thread. */

#endif	/* _FMOD_SETTINGS_H */
