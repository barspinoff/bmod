#include "helper_functions.h"
#include "Ogre.h"
#include "fmod_errors.h"
#include <QString>
#if defined Q_WS_MAC
  #include <CoreFoundation/CoreFoundation.h>
#endif

#if defined Q_WS_MAC
QString macBundlePath()
{
    CFURLRef    bundleURL           = CFBundleCopyBundleURL(CFBundleGetMainBundle());
    char        bundleArray[256]    = {0};
    
    CFURLGetFileSystemRepresentation(bundleURL, true, (UInt8 *)bundleArray, sizeof(bundleArray));
    CFRelease(bundleURL);
	
    return QString(bundleArray);
}
#endif
