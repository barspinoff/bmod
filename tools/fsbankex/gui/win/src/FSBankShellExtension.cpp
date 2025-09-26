// FSBankShellExtension.cpp : Implementation of CFSBankShellExtension


#include <atlconv.h>  // for ATL string conversion macros

#include "stdafx.h"
#include "FSBankShellExtension.h"

#include "MenuItem.h"

CREATE_MENUITEM( "Create FSB", 
                 IDB_FMODLOGO, 
                 "Build a FMOD Soundbank (FSB) file using the selected sound(s)")
{
    String path;
    getRegistryKey("software\\fmod\\fsbank ex", "install_dir", &path);

    LOG(path.c_str());
    String cmd;
    LOG(cmd.c_str());
    cmd.append( path.c_str() );
    LOG(cmd.c_str());
    cmd.append( _T("\\fsbankexcl.exe") );
    LOG(cmd.c_str());
    cmd.append( _T(" ") );
    LOG(cmd.c_str());

    // add source files to the commandline args
    for (StringList::const_iterator itr = fileNames.begin(); itr != fileNames.end(); ++itr)
    {
        cmd.append( (*itr).c_str() );
        LOG(cmd.c_str());
        //seperated by whitespace
        cmd.append( _T(" ") );
        LOG(cmd.c_str());
    }

    //set the output filename to the first file selected
    cmd.append( _T("-o ") );
    LOG(cmd.c_str());
    {
        const String& firstFile = *fileNames.begin();
        size_t index = firstFile.find_last_of( _T(".") );
        cmd.append( firstFile.substr(0,index) );
        LOG(cmd.c_str());
        cmd.append( _T(".fsb") );
        LOG(cmd.c_str());
    }

    //use the default profile
    cmd.append( _T(" -p default") );
    LOG( _T("FINAL COMMAND:") );
    LOG(cmd.c_str());

    //PAS should this use ShellExecute??
    System(cmd.c_str());
}

// CFSBankShellExtension
CFSBankShellExtension::CFSBankShellExtension()
{
}

STDMETHODIMP CFSBankShellExtension::Initialize ( 
  LPCITEMIDLIST pidlFolder,
  LPDATAOBJECT pDataObj, /* use this to access file names (it's an array?) */
  HKEY hProgID )
{
    FORMATETC fmt = { CF_HDROP, NULL, DVASPECT_CONTENT, -1, TYMED_HGLOBAL };
    STGMEDIUM stg = { TYMED_HGLOBAL };
    HDROP     hDrop;

    // Look for CF_HDROP data in the data object. If there
    // is no such data, return an error back to Explorer.
    if ( FAILED(pDataObj->GetData(&fmt, &stg)) ) 
    { 
        ReleaseStgMedium(&stg);
        return E_INVALIDARG; 
    }

    // Get a pointer to the actual data.
    hDrop = (HDROP)GlobalLock(stg.hGlobal);

    // Make sure it worked.
    if ( NULL == hDrop )
    {
        GlobalUnlock ( stg.hGlobal );
        ReleaseStgMedium ( &stg );
        return E_INVALIDARG;
    }

    // Sanity check (?) make sure there is at least one filename.
    UINT uNumFiles = DragQueryFile ( hDrop, 0xFFFFFFFF, NULL, 0 );
    HRESULT hr = S_OK;
  
    if ( 0 == uNumFiles )
    {
        GlobalUnlock ( stg.hGlobal );
        ReleaseStgMedium ( &stg );
        return E_INVALIDARG;
    }
 
    // Determine how many files are involved in this operation.
    uNumFiles = DragQueryFile ( hDrop, 0xFFFFFFFF, NULL, 0 );

    for (UINT uFile = 0; uFile < uNumFiles; ++uFile)
    {
        TCHAR fileName[MAX_PATH];

        // Get the next filename.
        if ( !DragQueryFile(hDrop, uFile, fileName, MAX_PATH) ) 
        { 
            continue; 
        }

        mFileNames.push_back(fileName);
    }

    GlobalUnlock ( stg.hGlobal );
    ReleaseStgMedium ( &stg );

    return hr;
}

HRESULT CFSBankShellExtension::QueryContextMenu (
  HMENU hmenu, 
  UINT uMenuIndex, 
  UINT uidFirstCmd,
  UINT uidLastCmd, 
  UINT uFlags )
{
    // If the flags include CMF_DEFAULTONLY then we shouldn't do anything.
    if (uFlags & CMF_DEFAULTONLY) 
    { 
        return MAKE_HRESULT(SEVERITY_SUCCESS, FACILITY_NULL, 0); 
    }

    // add our items to the context menu
    int i;
    for (i = 0; i < MenuItem::list.size(); ++i)
    {
        MenuItem *item = MenuItem::list.at(i);
        InsertMenu(hmenu, uMenuIndex, MF_BYPOSITION, uidFirstCmd, item->itemText);
        
        // Set the bitmap for the register item.
        if (item->icon != NULL)
        {
            SetMenuItemBitmaps(hmenu, uMenuIndex, MF_BYPOSITION, item->icon, NULL);
        }
        ++uMenuIndex;
        ++uidFirstCmd;
    }

    return MAKE_HRESULT(SEVERITY_SUCCESS, FACILITY_NULL, i);
}

HRESULT CFSBankShellExtension::GetCommandString (
  UINT_PTR idCmd, 
  UINT uFlags, 
  UINT* pwReserved,
  LPSTR pszName, 
  UINT cchMax )
{
    USES_CONVERSION;
 
    // Check idCmd, it must be 0 since we have only one menu item.
    if ( idCmd >= MenuItem::list.size() ) //PAS : TODO test that '>=' is correct!!
    { 
        return E_INVALIDARG;
    }

    // If Explorer is asking for a help string, copy our string into the
    // supplied buffer.
    if ( uFlags & GCS_HELPTEXT )
    {
        LPCTSTR szText = MenuItem::list.at(idCmd)->helpText;

        if ( uFlags & GCS_UNICODE )
        {
            // We need to cast pszName to a Unicode string, and then use the
            // Unicode string copy API.
            lstrcpynW( (LPWSTR)pszName, T2CW(szText), cchMax );
        }
        else
        {
            // Use the ANSI string copy API to return the help string.
            lstrcpynA( pszName, T2CA(szText), cchMax );
        }
 
        return S_OK;
    }
 
    return E_INVALIDARG;
}

HRESULT CFSBankShellExtension::InvokeCommand (
  LPCMINVOKECOMMANDINFO pCmdInfo )
{
    // If lpVerb really points to a string, ignore this function call and bail out.
    if ( 0 != HIWORD(pCmdInfo->lpVerb) )
    {
        return E_INVALIDARG;
    }
 
    // Get the command index - the only valid one is 0.
    int index = LOWORD(pCmdInfo->lpVerb);
    if (MenuItem::list.size() <= index)
    {
        return E_INVALIDARG;
    }

    //run the system commnd for this item
    MenuItem::list.at(index)->invoke(pCmdInfo->hwnd, mFileNames);

    return S_OK; 
}