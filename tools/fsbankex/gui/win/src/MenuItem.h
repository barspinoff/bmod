#ifndef MENU_ITEM_H
#define MENU_ITEM_H

//// DO NOT INCLUDE THIS HEADER IN MULTIPLE PLACES!!

#include "Types.h"

/*
    Debugging
*/
#if defined(_DEBUG) && 0
void LOG(const TCHAR *msg)
{
    FILE *temp;
    fopen_s(&temp, "C:\\output.txt", "a+");
    //fwprintf(temp, L"\LOG: ");
    fwprintf(temp, msg);
    fwprintf(temp, L"\n");
    fclose(temp);
}
#else
inline void LOG(const TCHAR *msg) {} //noop
#endif

/*
    Execute process
*/
DWORD executeProcess(String exePath, String executableName, String args, DWORD SecondsToWait)
{
    size_t iMyCounter = 0, iPos = 0;
    DWORD dwExitCode = 0, iReturnVal = 0;
    String sTempStr = _T("");

    /* - NOTE - You should check here to see if the exe even exists */

    /* Add a space to the beginning of the Parameters */
    if (args.size() != 0)
    {
        if (args[0] != _T(' '))
        {
            args.insert(0, _T(" "));
        }
    }

    /* The first parameter needs to be the exe itself */
    sTempStr = exePath;
    iPos = sTempStr.find_last_of( _T("\\") );
    sTempStr.erase(0, iPos +1);
    args = sTempStr.append(args);

     /* CreateProcessW can modify Parameters thus we allocate needed memory */
    TCHAR *argsCopy = new TCHAR[args.size() + 1];
    if (argsCopy == NULL)
    {
        return 1;
    }
#ifdef UNICODE
    wcscpy_s(argsCopy, args.size() + 1, args.c_str());
#else
    cscpy_s(argsCopy, args.size() + 1, args.c_str());
#endif

    /* CreateProcess API initialization */
    STARTUPINFOW siStartupInfo = {0};
    siStartupInfo.cb = sizeof(siStartupInfo);
    PROCESS_INFORMATION piProcessInfo = {0};

    if (CreateProcess(const_cast<LPCWSTR>(exePath.c_str()),
                            argsCopy, 0, 0, false,
                            CREATE_DEFAULT_ERROR_MODE, 0, 0,
                            &siStartupInfo, &piProcessInfo) != false)
    {
        /* Watch the process. */
        dwExitCode = WaitForSingleObject(piProcessInfo.hProcess, (SecondsToWait * 1000));
    }
    else
    {
        /* CreateProcess failed */
        iReturnVal = GetLastError();
    }

    /* Free memory */
    delete [] argsCopy;
    argsCopy = 0;

    /* Release handles */
    CloseHandle(piProcessInfo.hProcess);
    CloseHandle(piProcessInfo.hThread);

    return iReturnVal;
} 


/*
    getRegistryKey
*/
#define getRegistryKey(_path_, _name_, _string_ptr_)  getRegistryKeyReal( _T( _path_ ), _T( _name_ ), _string_ptr_ )
void getRegistryKeyReal(LPCTSTR path, LPCTSTR name, String *value)
{
    if (path == NULL ||
        name == NULL )
    {
        LOG(L"invalid args!");
        return;
    }

    HKEY hKey = 0;

    /*  
      __in      HKEY    hKey,
      __in_opt  LPCTSTR lpSubKey,
      __out     PHKEY   phkResult
    */
    if(RegOpenKey(HKEY_CURRENT_USER, path, &hKey) != ERROR_SUCCESS)
    {
        LOG(L"can not open key");
        return;
    }
    
    DWORD dwType = REG_SZ;
    DWORD bufferSize = 0;
    /*
      __in         HKEY    hKey,
      __in_opt     LPCTSTR lpValueName,
      __reserved   LPDWORD lpReserved,
      __out_opt    LPDWORD lpType,
      __out_opt    LPBYTE  lpData,
      __inout_opt  LPDWORD lpcbData
    */
    if(!RegQueryValueEx(hKey, name, NULL, &dwType, NULL, &bufferSize) == ERROR_SUCCESS)
    {
        //can not query for key value
        LOG(L"can not query for key value");
        return;
    }

    //create a string to return
    value->reserve(bufferSize);

    if(!RegQueryValueEx(hKey, name, NULL, &dwType, (LPBYTE)value->data(), &bufferSize) == ERROR_SUCCESS)
    {
        //can not query for key value
        LOG(L"can not query for key value");
        return;
    }

    RegCloseKey(hKey);    

    LOG(L"successfully got registry key:");
    LOG(value->c_str());
}


/*
    MenuItem

    This is an abstract class to inherit to create a menuitem. The CREATE_MENUITEM macro is
    provided for convenience. 

    TODO: get rid of the macro and just use a abstract base class with virt fns to item text
        and item help text

    Advantages:
     *more transparent
     *more flexible text can include file name (e.g. "Build drumloop.fsb")
    
    Requires:
     *curiously recurring template pattern so that the base class can create an instance
     (e.g.  class MyItem : public AbstractMenuItem<MyItem>  )

*/
struct MenuItem
{
    typedef std::vector<MenuItem*> ItemList;
    static ItemList list;

    MenuItem(TCHAR* _itemText, WORD _iconResourceIndex, TCHAR* _helpText) :
      itemText(_itemText),
      helpText(_helpText)
    { 
        icon = LoadBitmap(_AtlBaseModule.GetModuleInstance(), MAKEINTRESOURCE(_iconResourceIndex) );        
    }

    TCHAR  *itemText;        /* text which will appear in the context menu [unicode]*/
    HBITMAP icon;            /* value #define-d in resource.rc corresponding to a bitmap [int]*/
    TCHAR  *helpText;        /* fly by help text [unicode]*/
    virtual void invoke(HWND hwnd, const StringList& fileNames) =0; /* this will get triggered when the item is clicked*/
};
/*static*/ MenuItem::ItemList MenuItem::list;


// some C preprocessor tomfoolery to avoid name clashes
#define UNIQUE_ITEM_NAME                     MAKE_ITEM_NAME(__LINE__)
#define MAKE_ITEM_NAME(line)                 MAKE_ITEM_NAME2(line)
#define MAKE_ITEM_NAME2(line)                MenuItem_ ## line


/*
    CREATE_MENUITEM

    _text_     : string literal for the text this menu item should display [this must be an 8-bit string literal, any unicode translation will occur automatically]
    _icon_     : the name of the bitmap in resource.rc
    _helpText_ : string literal for the text this menu item should display [this must be an 8-bit string literal, any unicode translation will occur automatically]
*/
#define CREATE_MENUITEM( _text_ , _icon_ , _helpText_ )             \
    struct UNIQUE_ITEM_NAME : public MenuItem                       \
    {                                                               \
        UNIQUE_ITEM_NAME()                                          \
            : MenuItem( _T(_text_) , _icon_ , _T(_helpText_) )      \
        {                                                           \
            MenuItem::list.push_back(this);                         \
        }                                                           \
                                                                    \
        void invoke(HWND hwnd, const StringList& fileNames);        \
    };                                                              \
    namespace /*anonymous*/                                         \
    {                                                               \
        UNIQUE_ITEM_NAME UNIQUE_ITEM_NAME; /*create an instance*/   \
    }                                                               \
    void UNIQUE_ITEM_NAME::invoke(HWND hwnd, const StringList& fileNames)


#endif //MENU_ITEM_H