

/* this ALWAYS GENERATED file contains the definitions for the interfaces */


 /* File created by MIDL compiler version 6.00.0366 */
/* at Thu Nov 19 15:26:52 2009
 */
/* Compiler settings for .\shellextension.idl:
    Oicf, W1, Zp8, env=Win64 (32b run)
    protocol : dce , ms_ext, c_ext, robust
    error checks: allocation ref bounds_check enum stub_data 
    VC __declspec() decoration level: 
         __declspec(uuid()), __declspec(selectany), __declspec(novtable)
         DECLSPEC_UUID(), MIDL_INTERFACE()
*/
//@@MIDL_FILE_HEADING(  )

#pragma warning( disable: 4049 )  /* more than 64k source lines */


/* verify that the <rpcndr.h> version is high enough to compile this file*/
#ifndef __REQUIRED_RPCNDR_H_VERSION__
#define __REQUIRED_RPCNDR_H_VERSION__ 475
#endif

#include "rpc.h"
#include "rpcndr.h"

#ifndef __RPCNDR_H_VERSION__
#error this stub requires an updated version of <rpcndr.h>
#endif // __RPCNDR_H_VERSION__

#ifndef COM_NO_WINDOWS_H
#include "windows.h"
#include "ole2.h"
#endif /*COM_NO_WINDOWS_H*/

#ifndef __shellextension_h__
#define __shellextension_h__

#if defined(_MSC_VER) && (_MSC_VER >= 1020)
#pragma once
#endif

/* Forward Declarations */ 

#ifndef __IFSBankShellExtension_FWD_DEFINED__
#define __IFSBankShellExtension_FWD_DEFINED__
typedef interface IFSBankShellExtension IFSBankShellExtension;
#endif 	/* __IFSBankShellExtension_FWD_DEFINED__ */


#ifndef __FSBankShellExtension_FWD_DEFINED__
#define __FSBankShellExtension_FWD_DEFINED__

#ifdef __cplusplus
typedef class FSBankShellExtension FSBankShellExtension;
#else
typedef struct FSBankShellExtension FSBankShellExtension;
#endif /* __cplusplus */

#endif 	/* __FSBankShellExtension_FWD_DEFINED__ */


/* header files for imported files */
#include "oaidl.h"
#include "ocidl.h"

#ifdef __cplusplus
extern "C"{
#endif 

void * __RPC_USER MIDL_user_allocate(size_t);
void __RPC_USER MIDL_user_free( void * ); 

#ifndef __IFSBankShellExtension_INTERFACE_DEFINED__
#define __IFSBankShellExtension_INTERFACE_DEFINED__

/* interface IFSBankShellExtension */
/* [unique][helpstring][uuid][object] */ 


EXTERN_C const IID IID_IFSBankShellExtension;

#if defined(__cplusplus) && !defined(CINTERFACE)
    
    MIDL_INTERFACE("CB8E2FC6-1D13-49D9-BCC6-BA73220D33CE")
    IFSBankShellExtension : public IUnknown
    {
    public:
    };
    
#else 	/* C style interface */

    typedef struct IFSBankShellExtensionVtbl
    {
        BEGIN_INTERFACE
        
        HRESULT ( STDMETHODCALLTYPE *QueryInterface )( 
            IFSBankShellExtension * This,
            /* [in] */ REFIID riid,
            /* [iid_is][out] */ void **ppvObject);
        
        ULONG ( STDMETHODCALLTYPE *AddRef )( 
            IFSBankShellExtension * This);
        
        ULONG ( STDMETHODCALLTYPE *Release )( 
            IFSBankShellExtension * This);
        
        END_INTERFACE
    } IFSBankShellExtensionVtbl;

    interface IFSBankShellExtension
    {
        CONST_VTBL struct IFSBankShellExtensionVtbl *lpVtbl;
    };

    

#ifdef COBJMACROS


#define IFSBankShellExtension_QueryInterface(This,riid,ppvObject)	\
    (This)->lpVtbl -> QueryInterface(This,riid,ppvObject)

#define IFSBankShellExtension_AddRef(This)	\
    (This)->lpVtbl -> AddRef(This)

#define IFSBankShellExtension_Release(This)	\
    (This)->lpVtbl -> Release(This)


#endif /* COBJMACROS */


#endif 	/* C style interface */




#endif 	/* __IFSBankShellExtension_INTERFACE_DEFINED__ */



#ifndef __shellextensionLib_LIBRARY_DEFINED__
#define __shellextensionLib_LIBRARY_DEFINED__

/* library shellextensionLib */
/* [helpstring][version][uuid] */ 


EXTERN_C const IID LIBID_shellextensionLib;

EXTERN_C const CLSID CLSID_FSBankShellExtension;

#ifdef __cplusplus

class DECLSPEC_UUID("E094CB20-69B3-47ED-B588-CC44A83853F9")
FSBankShellExtension;
#endif
#endif /* __shellextensionLib_LIBRARY_DEFINED__ */

/* Additional Prototypes for ALL interfaces */

/* end of Additional Prototypes */

#ifdef __cplusplus
}
#endif

#endif


