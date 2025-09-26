//############################################################################
//##                                                                        ##
//##  EXAMW32.C                                                             ##
//##                                                                        ##
//##  Example of using Bink with BinkBuffers on Win32                       ##
//##                                                                        ##
//##  Author: Jeff Roberts                                                  ##
//##                                                                        ##
//############################################################################
//##                                                                        ##
//##  Copyright (C) RAD Game Tools, Inc.                                    ##
//##                                                                        ##
//##  For technical support, contact RAD Game Tools at 425 - 893 - 4300.    ##
//##                                                                        ##
//############################################################################

#include "bink.h"
#include <windows.h>
#include <stdio.h>


#define USEFMOD

#ifdef USEFMOD

#include "fmod.h"

S32 RADLINK BinkInitFMOD(struct BINKSND PTR4* bs, U32 freq, S32 bits, S32 chans, U32 flags, HBINK bink);
S32 RADLINK BinkReadyFMOD(struct BINKSND PTR4* bs);
S32 RADLINK BinkLockFMOD(struct BINKSND PTR4* bs, U8 PTR4* PTR4* addr, U32 PTR4* len);
S32 RADLINK BinkUnlockFMOD(struct BINKSND PTR4* bs, U32 filled);
void RADLINK BinkVolumeFMOD(struct BINKSND PTR4* bs, S32 volume);
void RADLINK BinkPanFMOD(struct BINKSND PTR4* bs, S32 pan);
void RADLINK BinkMixBinsFMOD(struct BINKSND PTR4* bs, U32 PTR4* mix_bins, U32 total);
void RADLINK BinkMixBinVolsFMOD(struct BINKSND PTR4* bs, U32 PTR4* vol_mix_bins, S32 PTR4* volumes, U32 total );
S32 RADLINK BinkOnOffFMOD(struct BINKSND PTR4* bs, S32 status);
S32 RADLINK BinkPauseFMOD(struct BINKSND PTR4* bs, S32 status);
void RADLINK BinkCloseFMOD(struct BINKSND PTR4* bs);

#define MAX_MIX 6
#define TOTAL_BUFFER_MS 1000  // must be at least 800

/* 
    Bink doesn't compensate for audio latency, the video will start immediately.
    The solution is to 
    1. Hold the first video frame by about 30-300ms while the audio starts.  Ie Wait until (bink->startsynctime) goes non-zero, and then subtract the latency value in ms from it.
    2. Use an audio 'speedup' technique.  If the audio is behind, the following defines will let FMOD speed up the audio (and pitch) until the audio catches up with the video.  This could take a few seconds depending on the settings.
*/

#define FMOD_DELAYVIDEO         0     /* METHOD 1: How many frames to delay. */  
#define FMOD_AUDIOSPEEDUP       2     /* METHOD 2: The audio will be sped up by this *percentage*.  0 = dont do this at all.  The pitch will be increased at the start of the movie by this amount.  The lower the number the more subtle the effect is, but the longer it will take for the audio to catch up.  The higher the number the more noticable the pitch bend is, but quicker for the audio to catch up.  A normal subtle value = 2.  It may depend on the video which patch you take. */
#define FMOD_AUDIOLATENCY       200   /* METHOD 2: How many ms behind are you and how many do you want to catch up by.  This may depend on the hardware but within 40ms is usually acceptable to the human ear. */

#define FMOD_NUMBUFFS           2     /* FMOD creates a double buffer, more = n buffers. */
static FMOD_SYSTEM *FMODSystem = 0;
static int          FMODSoundsTotal = 0;
static int          FMODSoundsCount = 0;

//
// Sound channel descriptor and access macro
//

typedef struct SNDCHANNEL        // Kept in bs->snddata array, must not exceed 128 bytes in size!
{
  S32 vol;
  S32 pan;
  S32 status;
  S32 paused;    // 1 if paused, 0 if playing
  U32 fill_pos;
  U32 fill_amt;
  U32 buffer_len;
  U32 buffer_lenbytes;
  U32 bytespersample;
  U32 min_sizebytes;    // minimum # of bytes to mix
  U32 latencyadjusted;
  float speakermix[8];
  FMOD_SOUND *Sound;
  FMOD_CHANNEL *Channel;
  void *ptr1;
  int len1;
} SNDCHANNEL;

#define BS ( ( SNDCHANNEL * ) ( & ( bs->snddata[ 0 ] ) ) )

#define BS_PRELOADING 0
#define BS_STREAMING  1


static void FMODSoundVolume( struct BINKSND PTR4* bs )
{
    F32 vol;

    vol = ( ( (F32) BS->vol ) / 32768.0f );

    if ( BS->Channel)
      FMOD_Channel_SetVolume(BS->Channel, vol);
}


static void FMODSoundShutdown( struct BINKSND PTR4* bs )
{
  if ( BS->Channel)
  {
    FMOD_Channel_Stop(BS->Channel);
    BS->Channel = 0;
  }

  if ( BS->Sound)
  {
    FMOD_Sound_Release(BS->Sound);
    BS->Sound = 0;
  }
}


/**********************************

    returns a one if a buffer range is ready
    if the mixer system starved, then record a sound dropout in bs->SoundDroppedOut

**********************************/

static int FMODSoundInit( struct BINKSND PTR4* bs )
{
    FMOD_RESULT result;

  if ( FMODSystem == 0 )
    return( 0 );

  BS->bytespersample  = (bs->bits * bs->chans ) / 8;

  BS->buffer_len      = (TOTAL_BUFFER_MS * bs->freq) / 1000L;
  BS->buffer_len      = (BS->buffer_len + 1023 ) & ~1023;
  BS->buffer_lenbytes = BS->buffer_len * BS->bytespersample;

  BS->min_sizebytes = 1024 * BS->bytespersample;

  BS->status = BS_PRELOADING;

  BS->speakermix[0] = 1.0f;
  BS->speakermix[1] = 1.0f;
  BS->speakermix[2] = 1.0f;
  BS->speakermix[3] = 1.0f;
  BS->speakermix[4] = 1.0f;
  BS->speakermix[5] = 1.0f;
  BS->speakermix[6] = 0.0f;
  BS->speakermix[7] = 0.0f;

  // create sound buffers and memory
  {
      FMOD_MODE mode = FMOD_OPENUSER | FMOD_LOOP_NORMAL | FMOD_SOFTWARE;

      FMOD_CREATESOUNDEXINFO exinfo;
      memset(&exinfo, 0, sizeof(FMOD_CREATESOUNDEXINFO));
      exinfo.cbsize = sizeof(FMOD_CREATESOUNDEXINFO);

      exinfo.defaultfrequency = bs->freq;
      exinfo.numchannels = bs->chans;
      exinfo.format = FMOD_SOUND_FORMAT_PCM16;
      exinfo.length = BS->buffer_lenbytes * FMOD_NUMBUFFS;

      result = FMOD_System_CreateSound(FMODSystem, 0, mode, &exinfo, &BS->Sound);
      if ( result != FMOD_OK)
        return( 0 );
  }

    FMODSoundsTotal++;

  return( 1 );
}





BINKSNDOPEN RADLINK BinkOpenFMOD(UINTa param)
{
    FMOD_RESULT result;

    FMODSystem = (FMOD_SYSTEM *)param;

    if (!FMODSystem)
    {
        result = FMOD_System_Create(&FMODSystem);
        if (result != FMOD_OK)
        {
            return 0;
        }
        result = FMOD_System_Init(FMODSystem, 32, FMOD_INIT_NORMAL | FMOD_INIT_ENABLE_PROFILE, 0);
        if (result != FMOD_OK)
        {
            return 0;
        }
    }
    
    FMODSoundsTotal = 0;
    FMODSoundsCount = 0;

    return &BinkInitFMOD;
}

S32 RADLINK BinkInitFMOD(struct BINKSND PTR4* bs, U32 freq, S32 bits, S32 chans, U32 flags, HBINK bink)
{
    unsigned int i;

    memset(bs, 0, sizeof(BINKSND));

    bs->SoundDroppedOut = 0;

    bs->freq  = freq;
    bs->bits  = bits;
    bs->chans = chans;

    i = bs->freq * ( bs->bits >> 3 ) * bs->chans;

    //
    // Calculate size of secondary buffer based on preferences
    //
    // Round fragment size to next higher power of 2 for maximum compatibility
    //


    //
    // Set initial values
    //

    BS->vol =  32767;
    BS->pan =  32767;

    //
    // Set initial status
    //

    BS->paused    = 0;
    bs->OnOff     = 1;

    bs->Ready = BinkReadyFMOD;
    bs->Lock = BinkLockFMOD;
    bs->Unlock = BinkUnlockFMOD;
    bs->Volume = BinkVolumeFMOD;
    bs->Pan = BinkPanFMOD;
    bs->Pause = BinkPauseFMOD;
    bs->SetOnOff = BinkOnOffFMOD;
    bs->Close = BinkCloseFMOD;
    bs->MixBins = BinkMixBinsFMOD;
    bs->MixBinVols = BinkMixBinVolsFMOD;

    //
    // Return success
    //

    if ( FMODSoundInit( bs ) == 0 )
        return( 0 );

    BS->fill_amt = BS->buffer_len;
    BS->fill_pos = 0;

    //
    // Set preferred amount of data to be passed in 16-bit sample units
    //

  bs->BestSizeIn16 = BS->min_sizebytes;

  if (bs->bits == 8)
  {
     bs->BestSizeIn16 *= 2;
  }

    bs->Latency = 0;

    return 1;
}

S32 RADLINK BinkReadyFMOD(struct BINKSND PTR4* bs)
{
    void *ptr = BS->Sound;
  if ( ( BS->paused ) || ( bs->OnOff == 0 ) || ( BS->Sound == 0 ) )
  {
      return( 0 );
  }

  if ( BS->status == BS_PRELOADING )
  {
    // we've still got data to fill
    return( 1 );
  }

  return( 1 );
}

S32 RADLINK BinkLockFMOD(struct BINKSND PTR4* bs, U8 PTR4* PTR4* addr, U32 PTR4* len)
{
    int posbytes = BS->fill_pos * BS->bytespersample;
    int lenbytes = BS->min_sizebytes;

  FMOD_Sound_Lock(BS->Sound, posbytes, lenbytes, addr, 0, len, 0);

  BS->ptr1 = *addr;
  BS->len1 = *len;

  return 1;
}

S32 RADLINK BinkUnlockFMOD(struct BINKSND PTR4* bs, U32 filledbytes)
{
    int filled = filledbytes / BS->bytespersample;

  // update our fill position and our fill amount
  BS->fill_pos += filled ;
  if ( BS->fill_pos >= BS->buffer_len * FMOD_NUMBUFFS )
    BS->fill_pos -= BS->buffer_len * FMOD_NUMBUFFS;

  BS->fill_amt -= filled;

  FMOD_Sound_Unlock(BS->Sound, BS->ptr1, 0, BS->len1, 0);

   // if we are preloading and we just filled up our buffer, start the playback
  if ( ( BS->status == BS_PRELOADING ) && ( BS->fill_amt == 0 ) && (!BS->paused ) )
  {
      if ( BS->Sound)
      {
        if (!FMODSoundsCount)
        {
            FMOD_System_LockDSP(FMODSystem);
        }

        FMOD_System_PlaySound(FMODSystem, FMOD_CHANNEL_FREE, BS->Sound, 1, &BS->Channel);
        FMOD_Channel_SetFrequency(BS->Channel, (float)((bs->freq * (100 + FMOD_AUDIOSPEEDUP)) / 100));  /* Set frequency faster to start with to get around latency issue. */
        FMOD_Channel_SetSpeakerMix(BS->Channel, BS->speakermix[0], BS->speakermix[1], BS->speakermix[2], BS->speakermix[3], BS->speakermix[4], BS->speakermix[5], BS->speakermix[6], BS->speakermix[7]);
        FMOD_Channel_SetPaused(BS->Channel, 0);
       
        FMODSoundsCount++;

        FMOD_Memory_GetStats(0,0, 1);

        if (FMODSoundsCount == FMODSoundsTotal)
        {
            FMOD_System_UnlockDSP(FMODSystem);
            FMODSoundsCount = 0;
        }
      }

      BS->status = BS_STREAMING;
  }
#if (FMOD_AUDIOSPEEDUP > 0)
  else
  {
        if (BS->Channel)
        {
            float freq;

            FMOD_Channel_GetFrequency(BS->Channel, &freq);

            if (freq != bs->freq)
            {
                unsigned int starthi, startlo;
                unsigned int hi, lo, bufferlength, numbuffers, latency;
                int outrate;

                FMOD_System_GetSoftwareFormat(FMODSystem, &outrate, 0,0,0,0,0);
                FMOD_System_GetDSPClock(FMODSystem, &hi, &lo);
                FMOD_System_GetDSPBufferSize(FMODSystem, &bufferlength, &numbuffers);
                FMOD_Channel_GetDelay(BS->Channel, FMOD_DELAYTYPE_DSPCLOCK_START, &starthi, &startlo);

                FMOD_64BIT_SUB(hi, lo, starthi, startlo);

                /*
                    If we're 10% fast, then if 10% of the currently passed time is bigger than the latency of the mixer, reset it back to normal.
                */
                latency = (numbuffers * bufferlength) + ((outrate * FMOD_AUDIOLATENCY) / 1000);   

                if ((lo * FMOD_AUDIOSPEEDUP) / 100 >= latency)
                {
                    if (!FMODSoundsCount)
                    {
                        FMOD_System_LockDSP(FMODSystem);
                    }

                    FMOD_Channel_SetFrequency(BS->Channel, (float)(bs->freq));
                    FMODSoundsCount++;

                    if (FMODSoundsCount == FMODSoundsTotal)
                    {
                        FMOD_System_UnlockDSP(FMODSystem);
                    }
                }
            }
        }
  }
#endif

  return( 1 );
}

void RADLINK BinkVolumeFMOD(struct BINKSND PTR4* bs, S32 volume)
{
  if ( volume >= 65536 )
    volume = 65535;
  BS->vol = volume; //mult64anddiv( ( volume + 1 ), 32767, 65536 );
  FMODSoundVolume( bs );
}

void RADLINK BinkPanFMOD(struct BINKSND PTR4* bs, S32 pan)
{
  if ( pan > 65536 )
    pan = 65536;
  BS->pan = pan;
//  FMODSoundPan( bs );
}

S32 RADLINK BinkOnOffFMOD(struct BINKSND PTR4* bs, S32 status)
{
  if ( ( status == 1 ) && ( bs->OnOff == 0 ) )
  {
    //
    // Set initial status
    //

    BS->status    = BS_PRELOADING;
    bs->OnOff     = 1;

    BS->fill_pos  = 0;

  //  if ( FMODSoundInit( bs ) )
    {

      //
      // Set initial status
      //

      bs->OnOff = 1;
    }

  }
  else if ( ( status == 0 ) && ( bs->OnOff == 1 ) )
  {
//    FMODSoundShutdown( bs );
    bs->OnOff = 0;
  }

  return( bs->OnOff );
}

S32 RADLINK BinkPauseFMOD(struct BINKSND PTR4* bs, S32 status)
{
  if ( status )
  {
    if (BS->Channel)
        FMOD_Channel_SetPaused(BS->Channel, 1);

    BS->paused = 1;
  }
  else
  {
    if ( BS->Channel )
        FMOD_Channel_SetPaused(BS->Channel, 0);
    BS->paused = 0;
  }
  return( BS->paused );
}

void RADLINK BinkMixBinVolsFMOD(struct BINKSND PTR4* bs, U32 PTR4* bins, S32 PTR4* volumes, U32 total )
{
  U32 i;

  if ( total > 6 )
    total = 6;

  for( i = 0 ; i < 6 ; i++ )
    BS->speakermix[ i ] = 0.0f;

  for( i = 0 ; i < total ; i++ )
  {
    F32 vol;
    
    if ( volumes )
    {
      vol = ( volumes[ i ] >= 32767 ) ? 1.0f : ( ( (F32) volumes[ i ] ) / 32768.0f );
    }
    else
    {
      vol = 1.0f;
    }

    BS->speakermix[i] = vol; 
  }

}


void RADLINK BinkMixBinsFMOD(struct BINKSND PTR4* bs, U32 PTR4* mix_bins, U32 total)
{
    BinkMixBinVolsFMOD( bs, mix_bins, 0, total );
}



void RADLINK BinkCloseFMOD(struct BINKSND PTR4* bs)
{
      FMODSoundShutdown( bs );
}

typedef BINKSNDOPEN  (RADLINK PTR4* BINKSNDSYSOPEN) (UINTa param);



#define BinkSoundUseFMOD(_fmod) BinkSetSoundSystem(BinkOpenFMOD,(UINTa)_fmod)

#endif








//
// Example globals
//

static HBINK Bink = 0;
static HBINKBUFFER Bink_buffer = 0;


//############################################################################
//##                                                                        ##
//## Clear_to_black - just fills a window with black pixels.                ##
//##                                                                        ##
//############################################################################

static void Clear_to_black( HWND window )
{
  PAINTSTRUCT ps;
  HDC dc;

  //
  // Get the repaint DC and then fill the window with black.
  //

  dc = BeginPaint( window, &ps );

  PatBlt( dc, 0, 0, 4096, 4096, BLACKNESS );

  EndPaint( window, &ps );
}

//############################################################################
//##                                                                        ##
//## WindowProc - the main window message procedure.                        ##
//##                                                                        ##
//############################################################################

LRESULT WINAPI WindowProc( HWND   window,
                           UINT   message,
                           WPARAM wparam,
                           LPARAM lparam )
{

  switch( message )
  {
    //
    // Just close the window if the user hits a key.
    //

    case WM_CHAR:
      DestroyWindow( window );
      break;

    //
    // Pause/resume the video when the focus changes.
    //

    case WM_KILLFOCUS:
      BinkPause( Bink, 1 );
      break;

    case WM_SETFOCUS:
      BinkPause( Bink, 0 );
      break;

    //
    // Handle the window paint messages.
    //

    case WM_PAINT:
      Clear_to_black( window );

      //
      // Redraw the frame (or the color mask for overlays).
      //

      if ( Bink_buffer )
        BinkBufferBlit( Bink_buffer, 0, 1 );

      return( 0 );

    case WM_ERASEBKGND:
      return( 1 );

    //
    // Handle the window being moved.
    //

    case WM_WINDOWPOSCHANGING:
      //
      // Is the window even being moved?
      //

      if ( ! ( ( ( WINDOWPOS* )lparam )->flags & SWP_NOMOVE ) )
      {

        if ( Bink_buffer )
        {
          S32 x,y;

          //
          // Yup, it's being moved - ask the BinkBuffer API to align the
          //   coordinates to a fast boundary.
          //

          x = ( ( WINDOWPOS* )lparam )->x;
          y = ( ( WINDOWPOS* )lparam )->y;
          BinkBufferCheckWinPos( Bink_buffer, &x, &y );
          ( ( WINDOWPOS* )lparam )->x = x;
          ( ( WINDOWPOS* )lparam )->y = y;
        }

      }
      break;

    case WM_WINDOWPOSCHANGED:
      //
      // Tell the BinkBuffer API when the window moves.
      //

      if ( Bink_buffer )
        BinkBufferSetOffset( Bink_buffer, 0, 0 );
      break;

    //
    // Post the quit message.
    //
    case WM_DESTROY:
      PostQuitMessage( 0 );
      return( 0 );
  }

  //
  // Call the OS default window procedure.
  //

  return( DefWindowProc( window, message, wparam, lparam ) );
}


//############################################################################
//##                                                                        ##
//## Build_window_handle - creates a window class and window handle.        ##
//##                                                                        ##
//############################################################################

static HWND Build_window_handle( HINSTANCE instance,
                                 HINSTANCE previous_instance )
{
  //
  // Create the window class if this is the first instance.
  //

  if ( !previous_instance )
  {
    WNDCLASS wc;

    wc.style = 0;
    wc.lpfnWndProc = WindowProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = instance;
    wc.hIcon = LoadIcon( instance, MAKEINTRESOURCE( 101 ) );
    wc.hCursor = LoadCursor( 0, IDC_ARROW );;
    wc.hbrBackground = 0;
    wc.lpszMenuName = 0;
    wc.lpszClassName = "BinkExam";

    //
    // Try to register the class.
    //

    if ( !RegisterClass( &wc ) )
    {
      return( 0 );
    }
  }

  //
  // Return the new window with a tiny initial default size (it is resized
  //   later on with the help of the BinkBuffer API).
  //

  return( CreateWindow( "BinkExam",
                        "Bink Example Player",
                        WS_CAPTION|WS_POPUP|WS_CLIPCHILDREN|
                        WS_SYSMENU|WS_MINIMIZEBOX,
                        64, 64,
                        64, 64,
                        0, 0, instance,0 ) );
}

//############################################################################
//##                                                                        ##
//## Show_next_frame - advances to the next Bink frame.                     ##
//##                                                                        ##
//############################################################################

static void Show_next_frame( HBINK bink,
                             HBINKBUFFER bink_buffer,
                             HWND window )
{
  //
  // Decompress the Bink frame.
  //

  BinkDoFrame( bink );
    
  //
  // Lock the BinkBuffer so that we can copy the decompressed frame into it.
  //

  if ( BinkBufferLock( bink_buffer ) )
  {
    //
    // Copy the decompressed frame into the BinkBuffer (this might be on-screen).
    //

    BinkCopyToBuffer( bink,
                      bink_buffer->Buffer,
                      bink_buffer->BufferPitch,
                      bink_buffer->Height,
                      0,0,
                      bink_buffer->SurfaceType );

    //
    // Unlock the BinkBuffer.
    //

    BinkBufferUnlock( bink_buffer );
  }

  //
  // Tell the BinkBuffer to blit the pixels onto the screen (if the
  //   BinkBuffer is using an off-screen blitting style).
  //

  BinkBufferBlit( bink_buffer,
                  bink->FrameRects,
                  BinkGetRects( bink, bink_buffer->SurfaceType ) );

  //
  // Are we at the end of the movie?
  //
  
  if ( 0 ) //bink->FrameNum == bink->Frames )       /* Enable this to stop the video at end */
  {
    //
    // Yup, close the window.
    //

    DestroyWindow( window );
  }
  else
  {   
#ifdef FMOD_DELAYVIDEO
    static int frame = 0;
    frame++;
    if (frame > FMOD_DELAYVIDEO)
#endif    
    
    //
    // Nope, advance to the next frame.
    //
    BinkNextFrame( bink );
  }
}


//############################################################################
//##                                                                        ##
//## WinMain - the primary function entry point                             ##
//##                                                                        ##
//############################################################################

int PASCAL WinMain( HINSTANCE instance,
                    HINSTANCE previous_instance,
                    LPSTR cmd_line,
                    int cmd_show )
{
  //
  // Win32 locals.
  //
#ifdef USEFMOD
  FMOD_SYSTEM *system;
  FMOD_RESULT result;
#endif
  HWND window = 0;
  MSG msg;

  //
  // Try to create our window.
  //

  window = Build_window_handle( instance,
                                previous_instance );
  if ( !window )
  {
    MessageBox( 0,
                "Error creating window.",
                "Windows",
                MB_OK | MB_ICONSTOP );
    return( 1 );
  }


#ifdef USEFMOD
    {
        unsigned int     version; 
        int              numdrivers; 
        FMOD_SPEAKERMODE speakermode; 
        FMOD_CAPS        caps; 
        char             name[256]; 

        /* 
            Create a System object and initialize. 
        */ 
        result = FMOD_System_Create(&system); 
        if (result != FMOD_OK)
        {
            return 0;
        }

    
        result = FMOD_System_GetVersion(system, &version); 
        if (result != FMOD_OK)
        {
            return 0;
        }


        if (version < FMOD_VERSION) 
        { 
            printf("Error!  You are using an old version of FMOD %08x.  This program requires %08x\n", version, FMOD_VERSION); 
            return 0; 
        } 
    
        result = FMOD_System_GetNumDrivers(system, &numdrivers); 
        if (result != FMOD_OK)
        {
            return 0;
        }


        if (numdrivers == 0) 
        { 
            result = FMOD_System_SetOutput(system, FMOD_OUTPUTTYPE_NOSOUND); 
            if (result != FMOD_OK)
            {
                return 0;
            }
        } 
        else 
        { 
            result = FMOD_System_GetDriverCaps(system, 0, &caps, 0, &speakermode); 
            if (result != FMOD_OK)
            {
                return 0;
            }

            result = FMOD_System_SetSpeakerMode(system, speakermode);       /* Set the user selected speaker mode. */ 
            if (result != FMOD_OK)
            {
                return 0;
            }


            if (caps & FMOD_CAPS_HARDWARE_EMULATED)             /* The user has the 'Acceleration' slider set to off!  This is really bad for latency!. */ 
            {                                                   /* You might want to warn the user about this. */ 
                result = FMOD_System_SetDSPBufferSize(system, 1024, 10); 
                if (result != FMOD_OK)
                {
                    return 0;
                }
            } 

            result = FMOD_System_GetDriverInfo(system, 0, name, 256, 0); 
            if (result != FMOD_OK)
            {
                return 0;
            }


            if (strstr(name, "SigmaTel"))   /* Sigmatel sound devices crackle for some reason if the format is PCM 16bit.  PCM floating point output seems to solve it. */ 
            { 
                result = FMOD_System_SetSoftwareFormat(system, 48000, FMOD_SOUND_FORMAT_PCMFLOAT, 0,0, FMOD_DSP_RESAMPLER_LINEAR); 
                if (result != FMOD_OK)
                {
                    return 0;
                }

            } 
        } 

        result = FMOD_System_Init(system, 100, FMOD_INIT_NORMAL, 0); 
        if (result == FMOD_ERR_OUTPUT_CREATEBUFFER)         /* Ok, the speaker mode selected isn't supported by this soundcard.  Switch it back to stereo... */ 
        { 
            result = FMOD_System_SetSpeakerMode(system, FMOD_SPEAKERMODE_STEREO); 
            if (result != FMOD_OK)
            {
                return 0;
            }

            
            result = FMOD_System_Init(system, 100, FMOD_INIT_NORMAL, 0);/* ... and re-init. */ 
            if (result != FMOD_OK)
            {
                return 0;
            }
        } 
    }

  //
  // Tell Bink to use FMOD (must be before BinkOpen)!
  //
  BinkSoundUseFMOD( system );

  if (1)
  {

    //
    // Tell Bink to play all of the 5.1 tracks
    //

    S32 volumes[ 6 ];
    U32 TrackIDsToPlay[ 4 ] = { 0, 1, 2, 3 };
  
    BinkSetSoundTrack( 4, TrackIDsToPlay );
  
    //
    // Try to open the Bink file.
    //
  
    Bink = BinkOpen( cmd_line, BINKSNDTRACK );

    //
    // Now route the sound tracks to the correct speaker
    //
  
    volumes[ 0 ] = 32768;  
    volumes[ 1 ] = 32768; 
    volumes[ 2 ] = 0;  
    volumes[ 3 ] = 0; 
    volumes[ 4 ] = 0;  
    volumes[ 5 ] = 0;
    BinkSetMixBinVolumes( Bink, 0, 0, volumes, 6 );

    volumes[ 0 ] = 0;  
    volumes[ 1 ] = 0; 
    volumes[ 2 ] = 32768;
    volumes[ 3 ] = 0; 
    volumes[ 4 ] = 0;  
    volumes[ 5 ] = 0;
    BinkSetMixBinVolumes( Bink, 1, 0, volumes, 6 );

    volumes[ 0 ] = 0;  
    volumes[ 1 ] = 0; 
    volumes[ 2 ] = 0;
    volumes[ 3 ] = 32768;
    volumes[ 4 ] = 0;  
    volumes[ 5 ] = 0;
    BinkSetMixBinVolumes( Bink, 2, 0, volumes, 6 );


    volumes[ 0 ] = 0;  
    volumes[ 1 ] = 0; 
    volumes[ 2 ] = 0;
    volumes[ 3 ] = 0;
    volumes[ 4 ] = 32768; 
    volumes[ 5 ] = 32768;
    BinkSetMixBinVolumes( Bink, 3, 0, volumes, 6 );
  }
  else
  {
    Bink = BinkOpen( cmd_line, 0 );
  }
#else
  //
  // Tell Bink to use DirectSound (must be before BinkOpen)!
  //

  BinkSoundUseDirectSound( 0 );

  //
  // Try to open the Bink file.
  //

  Bink = BinkOpen( cmd_line, 0 );

#endif
  
  if ( !Bink )
  {
    MessageBox( window,
                BinkGetError( ),
                "Bink Error",
                MB_OK | MB_ICONSTOP );

    DestroyWindow( window );
    return( 3 );
  }

  //
  // Try to open the Bink buffer.
  //

  Bink_buffer = BinkBufferOpen( window, Bink->Width, Bink->Height, 0 );
  if ( !Bink_buffer )
  {
    MessageBox( window,
                BinkBufferGetError( ),
                "Bink Error",
                MB_OK | MB_ICONSTOP );

    DestroyWindow( window );
    BinkClose( Bink );

    return( 4 );
  }

  //
  // Size the window such that its client area exactly fits our Bink movie.
  //

  SetWindowPos( window, 0,
                0, 0,
                Bink_buffer->WindowWidth,
                Bink_buffer->WindowHeight,
                SWP_NOMOVE );

  //
  // Now display the window and start the message loop.
  //

  ShowWindow( window, cmd_show );

  for ( ; ; )
  {
    //
    // Are there any messages to handle?
    //

    if ( PeekMessage( &msg, 0, 0, 0, PM_REMOVE ) )
    {
      //
      // Yup, handle them.
      //

      if ( msg.message == WM_QUIT )
        break;

      TranslateMessage( &msg );
      DispatchMessage( &msg );
    }
    else
    {
      //
      // Is it time for a new Bink frame?
      //

      if ( !BinkWait( Bink ) )
      {
        //
        // Yup, draw the next frame.
        //

        Show_next_frame( Bink,
                         Bink_buffer,
                         window );
#ifdef USEFMOD
        FMOD_System_Update(FMODSystem);
#endif        
      }
      else
      {
        //
        // Nope, give the rest of the system a chance to run (1 ms).
        //

        Sleep( 1 );
      }
    }
  }

  //
  // Close the Bink file.
  //

  if ( Bink )
  {
    BinkClose( Bink );
    Bink = 0;
  }

  //
  // Close the Bink buffer.
  //

  if ( Bink_buffer )
  {
    BinkBufferClose( Bink_buffer );
    Bink_buffer = 0;
  }

  //
  // And exit.
  //

  return( 0 );
}


// some stuff for the RAD build utility
// @cdep pre $DefaultsWin3264EXE
// @cdep pre $requiresbinary(winmm.lib)
// @cdep pre $requiresbinary($builddir\binkw$platnum.lib)
// @cdep post $BuildWin3264EXE

