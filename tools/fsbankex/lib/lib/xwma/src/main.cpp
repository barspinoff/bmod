#include "../inc/xwmaencoder.h"

extern "C"
{   

HRESULT __declspec(dllexport) FMOD_XWMAEncoder(
    const BYTE *pInputBuffer,
    DWORD inputBufferSize,
    const WAVEFORMATEX *pInputFormat,
    DWORD outputBitrate,
    BYTE **ppEncodedBuffer,
    DWORD *pEncodedBufferSize,
    WAVEFORMATEX **ppEncodedBufferFormat,
    DWORD *pEncodedBufferFormatSize,
    DWORD **ppDecodedPacketCumulativeBytes,
    DWORD *pDecodedPacketCumulativeBytesSize)
{
    return XWMAEncoder(pInputBuffer, inputBufferSize, pInputFormat, outputBitrate, ppEncodedBuffer, pEncodedBufferSize, ppEncodedBufferFormat, pEncodedBufferFormatSize, ppDecodedPacketCumulativeBytes, pDecodedPacketCumulativeBytesSize);
}

void __declspec(dllexport) FMOD_XWMAFree(void *buff)
{
    free(buff);
}

}
