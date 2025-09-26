#include "fmod_settings.h"

#include "fmod.h"
#include "fmod_debug.h"
#include "fmod_memory.h"
#include "fmod_os_misc.h"
#include "fmod_string.h"

#include <assert.h>
//#include <dlfcn.h>
#include <errno.h>
//#include <pthread.h>
//#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
//#include <sys/time.h>
//#include <unistd.h>
#include <limits.h>
//#include <android/log.h>
//#include "cpu-features.h"
#include <Windows.h>
#include <time.h>
#include "MeteredSection.h"

FMOD_OS_CRITICALSECTION *gResolveCrit;

int gSizeofCriticalSection  = sizeof(CRITICAL_SECTION);
int gSizeofSemaphore = sizeof(METERED_SECTION);

/*
	[DESCRIPTION]
    OS based memory alloc

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
void *FMOD_OS_Memory_Alloc(int size, FMOD_MEMORY_TYPE type)
{
    return malloc(size);
}


/*
	[DESCRIPTION]
    OS based memory re-alloc.

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
void *FMOD_OS_Memory_Realloc(void *ptr, int size, FMOD_MEMORY_TYPE type)
{
    return realloc(ptr, size);
}


/*
	[DESCRIPTION]
    OS based free

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
void FMOD_OS_Memory_Free(void *ptr, FMOD_MEMORY_TYPE type)
{
    free(ptr);
}


/*
	[DESCRIPTION]
 
	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_DriveStatus()
{
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_Open(const char *name, char *mode, int unicode, unsigned int *filesize, void **handle)
{
	HANDLE hFile;

	if (unicode)
		hFile = CreateFileW((LPCWSTR)name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	else
		hFile = CreateFileA((LPCSTR)name, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	*handle = hFile;

	if (hFile == INVALID_HANDLE_VALUE)
	{
		int err = GetLastError();

		if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND || err == ERROR_INVALID_NAME)
			return FMOD_ERR_FILE_NOTFOUND;

		FLOGC((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "FMOD_OS_File_Open", "GEtLastError = %08x (filename = %s)\n", err, name));
		return FMOD_ERR_FILE_BAD;
	}
	else
	{
		*filesize = GetFileSize(hFile, NULL);
	}

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_Close(void *handle)
{
    if (handle == INVALID_HANDLE_VALUE)
    {
		FLOGC((FMOD_DEBUG_LEVEL_ERROR, __FILE__, __LINE__, "FMOD_OS_File_Close", "closing invalid handle\n"));
		return FMOD_ERR_FILE_BAD;
    }

    CloseHandle(handle);

    return FMOD_OK; 
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_Cancel(void *handle)
{
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_Read(void *handle, void *buf, unsigned int count, unsigned int *read)
{
	DWORD rd;

	if (ReadFile(handle, buf, count, &rd, 0) == TRUE)
	{
		*read = rd;

		if (count != rd)
		{
			return FMOD_ERR_FILE_EOF;
		}
	}
	else
	{
		int err = GetLastError();

		return FMOD_ERR_FILE_BAD;
	}

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_File_Seek(void *handle, unsigned int offset)
{
    DWORD dwResult;

	dwResult = SetFilePointer(handle, offset, 0, 0);
	if (dwResult == INVALID_SET_FILE_POINTER)
    {
        return FMOD_ERR_FILE_BAD;
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Debug to console function

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Debug_OutputStr(const char *s)
{
	OutputDebugStringA(s);
	//printf("%s\n", s);
    
    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Gets the current time in microseconds.  (1000th of a millisecond)

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Time_GetUs(unsigned int *us)
{
	LARGE_INTEGER PerformanceCount, Frequency;

	if (QueryPerformanceCounter(&PerformanceCount))
	{
		QueryPerformanceFrequency(&Frequency);
		*us = 1000000 * int(PerformanceCount.QuadPart / Frequency.QuadPart);
	}
	else
		*us = 1000 * timeGetTime();
    
    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Gets the current time in milliseconds.  (1000th of a second)

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Time_GetMs(unsigned int *ms)
{
	*ms = timeGetTime();
    
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Time_Sleep(unsigned int ms)
{
    Sleep(ms);

    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Get a thread specific ID
    
	[REMARKS]
*/
FMOD_RESULT FMOD_OS_Thread_GetCurrentID(FMOD_UINT_NATIVE *id)
{
    assert(id);
    
    *id = (FMOD_UINT_NATIVE)GetCurrentThreadId();

    return FMOD_OK;
}

#ifdef FMOD_DEBUG
const DWORD MS_VC_EXCEPTION = 0x406D1388;
#pragma pack(push,8)
typedef struct tagTHREADNAME_INFO
{
	DWORD dwType; // Must be 0x1000.
	LPCSTR szName; // Pointer to name (in user addr space).
	DWORD dwThreadID; // Thread ID (-1=caller thread).
	DWORD dwFlags; // Reserved for future use, must be zero.
} THREADNAME_INFO;
#pragma pack(pop)
void SetThreadName(DWORD dwThreadID, const char* threadName) {
	THREADNAME_INFO info;
	info.dwType = 0x1000;
	info.szName = threadName;
	info.dwThreadID = dwThreadID;
	info.dwFlags = 0;
#pragma warning(push)
#pragma warning(disable: 6320 6322)
	__try {
		RaiseException(MS_VC_EXCEPTION, 0, sizeof(info) / sizeof(ULONG_PTR), (ULONG_PTR*)&info);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
	}
#pragma warning(pop)
}
#endif


/*
	[DESCRIPTION]
    Create a thread

	[REMARKS]
    Ignore priority, app is running unprivileged so using realtime scheduling will be ignored
    and will return an error in future versions (according to Google)
*/

FMOD_RESULT FMOD_OS_Thread_Create(const char *name, THREAD_RETURNTYPE (THREAD_CALLCONV*func)(void *param), void *param, FMOD_THREAD_PRIORITY priority, void *stack, int stacksize, void **handle)
{
    assert(func);
    assert(stack == NULL);  // pthread will allocate our stack size
    //assert(stacksize > 0); @SH_CODE return this
    assert(handle);

	if (!handle)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

	unsigned int id = 0;

	HANDLE uThread = (HANDLE)_beginthreadex(0, stacksize, (unsigned int (WINAPI* )(void*))func, param, 0, &id);

	*handle = uThread;

	if (uThread == NULL)
		return FMOD_ERR_MEMORY;

	int prio;
	switch ((int)priority)
	{
		
	case FMOD_THREAD_PRIORITY_VERYLOW:
	case FMOD_THREAD_PRIORITY_LOW:
	case FMOD_THREAD_PRIORITY_NORMAL:
	case FMOD_THREAD_PRIORITY_HIGH:
	case FMOD_THREAD_PRIORITY_VERYHIGH:
		prio = (int)priority;
		SetThreadPriority(uThread, prio);
		break;
	case FMOD_THREAD_PRIORITY_CRITICAL:
		SetThreadPriority(uThread, THREAD_BASE_PRIORITY_LOWRT);
		break;
	default:
		break;
	}

#ifdef FMOD_DEBUG
	SetThreadName(id, name);
#endif
    
    return FMOD_OK;
}


/*
	[DESCRIPTION]
    Destroy a thread
	 
	[REMARKS]
    Thread is created as detached so it will auto cleanup on thread close
*/
FMOD_RESULT FMOD_OS_Thread_Destroy(void *handle)
{
    assert(handle);

	CloseHandle(handle);

    return FMOD_OK;
}

CRITICAL_SECTION gMemoryCrit;

/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_CriticalSection_Create(FMOD_OS_CRITICALSECTION **crit, bool memorycrit)
{
#if 1
	CRITICAL_SECTION *mutex;

    if (!crit)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (memorycrit)
    {
        mutex = &gMemoryCrit;    /* Can't use alloc on the critical section used in the memory system. */
    }
    else
    {
		mutex = (CRITICAL_SECTION *)FMOD_Memory_Alloc(sizeof(CRITICAL_SECTION));
        if (!mutex)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    *crit = (FMOD_OS_CRITICALSECTION *)mutex;

	if (mutex)
	{
		InitializeCriticalSection(mutex);
	}

#else

    sem_t *sem = NULL;

    if (!crit)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    if (memorycrit)
    {
        sem = &gMemoryCrit;    /* Can't use alloc on the critical section used in the memory system. */
    }
    else
    {
        sem = (sem_t *)FMOD_Memory_Alloc(sizeof(sem_t));
        if (!sem)
        {
            return FMOD_ERR_MEMORY;
        }
    }

    sem_init(sem, 0, 1);

    *crit = (FMOD_OS_CRITICALSECTION *)sem;

#endif

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_CriticalSection_Free(FMOD_OS_CRITICALSECTION *crit, bool memorycrit)
{
    if (!crit)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

#if 1

	DeleteCriticalSection((CRITICAL_SECTION *)crit);

    if (memorycrit)
    {
        return FMOD_OK;
    }

    FMOD_Memory_Free(crit);

#else

    sem_destroy((sem_t *)crit);

    if (memorycrit)
    {
        return FMOD_OK;
    }

    FMOD_Memory_Free(crit);

#endif

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_CriticalSection_Enter(FMOD_OS_CRITICALSECTION *crit)
{
    if (!crit)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    EnterCriticalSection((CRITICAL_SECTION *)crit);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_CriticalSection_Leave(FMOD_OS_CRITICALSECTION *crit)
{
    if(!crit)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

	LeaveCriticalSection((CRITICAL_SECTION*)crit);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Semaphore_Create(FMOD_OS_SEMAPHORE **sema)
{
    METERED_SECTION *sem = NULL;

    if (!sema)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

	sem = CreateMeteredSection(0, 65535, "");

    if (!sem)
    {
        return FMOD_ERR_MEMORY;
    }

    *sema = (FMOD_OS_SEMAPHORE *)sem;

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Semaphore_Free(FMOD_OS_SEMAPHORE *sema)
{
	if (sema == INVALID_HANDLE_VALUE)
		return FMOD_ERR_INVALID_PARAM;

	CloseMeteredSection((METERED_SECTION*)sema);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Semaphore_Wait(FMOD_OS_SEMAPHORE *sema)
{
    if (!sema)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    
	EnterMeteredSection((METERED_SECTION*)sema, INFINITE);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Semaphore_Signal(FMOD_OS_SEMAPHORE *sema, bool interrupt)
{
    if (!sema)
    {
        return FMOD_ERR_INVALID_PARAM;
    }
    
	LeaveMeteredSection((METERED_SECTION*)sema, 1, NULL);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Library_Load(const char *dllname, FMOD_OS_LIBRARY **handle)
{
    if (!dllname || !handle)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *handle = (FMOD_OS_LIBRARY *)LoadLibraryA(dllname);
    if (!*handle)
    {
        return FMOD_ERR_FILE_NOTFOUND;
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Library_GetProcAddress(FMOD_OS_LIBRARY *handle, const char *procname, void **address)
{
	if (!handle || !address)
	{
		return FMOD_ERR_INVALID_PARAM;
	}

    *address = GetProcAddress((HMODULE)handle, procname);
    if (!*address)
    {
        return FMOD_ERR_FILE_BAD;
    }

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_Library_Free(FMOD_OS_LIBRARY *handle)
{
    if (!handle)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    FreeLibrary((HMODULE)handle);

    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
FMOD_RESULT FMOD_OS_CheckDriverList(bool *devicelistchanged)
{
#if !defined(FMOD_USE_GETGLOBALS)
	static int lastNumDrivers;

	int drivers_out = waveOutGetNumDevs();

	int drivers_total = waveInGetNumDevs() + drivers_out;

	*devicelistchanged = drivers_total != lastNumDrivers && lastNumDrivers != -1;
	lastNumDrivers = drivers_total;
#endif
    return FMOD_OK;
}


/*
	[DESCRIPTION]

	[PARAMETERS]
 
	[RETURN_VALUE]

	[REMARKS]

	[SEE_ALSO]
*/
#ifdef FMOD_SUPPORT_MEMORYTRACKER

int FMOD_OS_GetMemoryUsed()
{
    int total = 0;
	
	if (gResolveCrit)
		return gSizeofCriticalSection;

    return total;
}

#endif
