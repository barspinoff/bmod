/*
    fmod_event_net_cmdqueue.h - Network command queue class
    Copyright (c), Firelight Technologies Pty, Ltd. 2005.
*/

#ifndef __FMOD_EVENT_NET_CMDQUEUE_H__
#define __FMOD_EVENT_NET_CMDQUEUE_H__

namespace FMOD
{


class NetCmdQueue
{
    public :

    int   mBufferSize;
    char *mBuffer;
    char *mBufferEnd;
    char *mFreeCursor;
    char *mUsedCursor;

    NetCmdQueue();


    /*
        Initialisation
    */
    bool  init(int buffersize);
    void  release();

    /*
        Low-level buffer interface
    */
    void *getStartFree() { return mFreeCursor; }            // Get start of free buffer space
    void *getStartUsed() { return mUsedCursor; }            // Get start of used buffer space
    int   getLengthFree();                                  // Get length of free buffer space
    int   getLengthUsed();                                  // Get length of used buffer space
    int   getLengthFreeCont();                              // Get length of contiguous free buffer space
    int   getLengthUsedCont();                              // Get length of contiguous used buffer space
    int   getLengthUsedFrom(char *buf);
    bool  freeBytes(int bytes);                             // Free a number of bytes from the queue
    bool  useBytes(int bytes);                              // Use a number of bytes from the queue
    bool  isEmpty() { return mFreeCursor == mUsedCursor; }  // Returns true if buffer is empty

    /*
        High-level cmd interface
    */
    int   getNumCmds();                                     // Get number of cmds in the queue
    bool  pushCmd(void *cmd, int length);                   // Push a cmd onto the queue
    bool  peekCmd(void **cmd, int *length);                 // Get pointer to next cmd and its length
    bool  popCmd(void *cmd, int length);                    // Remove the next cmd from the queue and optionally copy it to supplied buffer
    int   getCmdLength(char *buf);                          // Get length in bytes of cmd pointed to by buf
};


}


#endif
