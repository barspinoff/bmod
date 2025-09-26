#include "fmod_settings.h"

#define INITGUID

#include "fmod_output_dsound.h"
#include "fmod_output_winmm.h"
#include "fmod_output_wasapi.h"
#include "fmod_output_asio.h"

#include "fmod_pluginfactory.h"
/*
[
	[DESCRIPTION]
    Register all available output modes for this platform

	[REMARKS]
    Ensure we have floating support here before any output mode starts
    pulling on the mixer
]
*/
FMOD_RESULT FMOD_OS_Output_Register(FMOD::PluginFactory *pluginfactory)
{
    // x86 always has SSE

#ifdef FMOD_SUPPORT_DSOUND
	CHECK_RESULT(pluginfactory->registerOutput(FMOD::OutputDSound::getDescriptionEx()));
#endif
#ifdef FMOD_SUPPORT_WINMM
    CHECK_RESULT(pluginfactory->registerOutput(FMOD::OutputWinMM::getDescriptionEx()));
#endif
#ifdef FMOD_SUPPORT_WASAPI
    CHECK_RESULT(pluginfactory->registerOutput(FMOD::OutputWASAPI::getDescriptionEx()));
#endif
#ifdef FMOD_SUPPORT_WASAPI
    CHECK_RESULT(pluginfactory->registerOutput(FMOD::OutputASIO::getDescriptionEx()));
#endif

    return FMOD_OK;
}


/*
[
	[DESCRIPTION]
    Report the default output mode

	[REMARKS]
]
*/
FMOD_RESULT FMOD_OS_Output_GetDefault(FMOD_OUTPUTTYPE *outputtype)
{
    if (!outputtype)
    {
        return FMOD_ERR_INVALID_PARAM;
    }

    *outputtype = FMOD_OUTPUTTYPE_DSOUND;

    // check wasapi availability
    HRESULT hr = CoInitialize(NULL);

    IMMDeviceEnumerator* pEnumerator = NULL;

    if SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, IID_PPV_ARGS(&pEnumerator)))
    {
        *outputtype = FMOD_OUTPUTTYPE_WASAPI;
        pEnumerator->Release();
    }

    if (hr <= S_FALSE)
        CoUninitialize();

    return FMOD_OK;
}

namespace FMOD
{
    FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_PCM = { STATIC_KSDATAFORMAT_SUBTYPE_PCM };
    FMOD_GUID FMOD_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT = { STATIC_KSDATAFORMAT_SUBTYPE_IEEE_FLOAT };
}
