// FSBankShellExtension.h : Declaration of the CFSBankShellExtension

#pragma once
#include "resource.h"       // main symbols

#include "shellextension.h"


#include <shlobj.h> /*new*/
#include <comdef.h> /*new*/

#include "Types.h"


#if defined(_WIN32_WCE) && !defined(_CE_DCOM) && !defined(_CE_ALLOW_SINGLE_THREADED_OBJECTS_IN_MTA)
# error "Single-threaded COM objects are not properly supported on Windows CE platform, such as the Windows Mobile platforms that do not include full DCOM support. Define _CE_ALLOW_SINGLE_THREADED_OBJECTS_IN_MTA to force ATL to support creating single-thread COM object's and allow use of it's single-threaded COM object implementations. The threading model in your rgs file was set to 'Free' as that is the only threading model supported in non DCOM Windows CE platforms."
#endif



// CFSBankShellExtension

class ATL_NO_VTABLE CFSBankShellExtension :
	public CComObjectRootEx<CComSingleThreadModel>,
	public CComCoClass<CFSBankShellExtension, &CLSID_FSBankShellExtension>,
    public IShellExtInit, /*new*/
    public IContextMenu /*new*/
{
public:
	CFSBankShellExtension();

DECLARE_REGISTRY_RESOURCEID(IDR_FSBANKSHELLEXTENSION)

DECLARE_NOT_AGGREGATABLE(CFSBankShellExtension)

BEGIN_COM_MAP(CFSBankShellExtension)    
    COM_INTERFACE_ENTRY(IShellExtInit)  /*new*/
    COM_INTERFACE_ENTRY(IContextMenu)   /*new*/
END_COM_MAP()


	DECLARE_PROTECT_FINAL_CONSTRUCT()

	HRESULT FinalConstruct()
	{
		return S_OK;
	}

	void FinalRelease()
	{
	} 

    // IShellExtensionInit
    STDMETHODIMP Initialize(LPCITEMIDLIST, LPDATAOBJECT, HKEY);       /*new*/

    // IContextMenu
    STDMETHODIMP GetCommandString(UINT_PTR, UINT, UINT*, LPSTR, UINT);/*new*/
    STDMETHODIMP InvokeCommand(LPCMINVOKECOMMANDINFO);                /*new*/
    STDMETHODIMP QueryContextMenu(HMENU, UINT, UINT, UINT, UINT);     /*new*/

private:
    StringList mFileNames;
};

OBJECT_ENTRY_AUTO(__uuidof(FSBankShellExtension), CFSBankShellExtension)
