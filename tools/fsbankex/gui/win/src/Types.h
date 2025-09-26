#ifndef TYPES_H
#define TYPES_H

//microsoft
#include "winnt.h"

//stl
#include <list>
#include <vector>


#ifdef UNICODE
# define System _wsystem
typedef std::basic_string<WCHAR> String;
#else
# define System system
typedef std::basic_string<char> String;
#endif

typedef std::list< String > StringList;



#endif //TYPES_H