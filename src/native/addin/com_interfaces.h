#pragma once
#include <windows.h>
#include <ole2.h>
#include <olectl.h>

// Định nghĩa tối thiểu các interface COM của Office (cùng IID/vtable với PIAs)
// để add-in không phụ thuộc .NET Framework hay Office PIAs lúc build/chạy.

struct __declspec(uuid("B65AD801-ABAF-11D0-BB8B-00A0C90F2744")) IDTExtensibility2 : public IDispatch
{
    virtual HRESULT __stdcall OnConnection(IDispatch* Application, int ConnectMode, IDispatch* AddInInst, SAFEARRAY** custom) = 0;
    virtual HRESULT __stdcall OnDisconnection(int RemoveMode, SAFEARRAY** custom) = 0;
    virtual HRESULT __stdcall OnAddInsUpdate(SAFEARRAY** custom) = 0;
    virtual HRESULT __stdcall OnStartupComplete(SAFEARRAY** custom) = 0;
    virtual HRESULT __stdcall OnBeginShutdown(SAFEARRAY** custom) = 0;
};

// IRibbonExtensibility là dual interface (kế thừa IDispatch): vtable gồm 7 slot IDispatch rồi mới tới GetCustomUI.
// (VBA có thể Implements IRibbonExtensibility vì đây là giao diện IDispatch.)
struct __declspec(uuid("000C0396-0000-0000-C000-000000000046")) IRibbonExtensibility : public IDispatch
{
    virtual HRESULT __stdcall GetCustomUI(BSTR RibbonID, BSTR* RibbonXml) = 0;
};

// IPictureDisp {7BF80981-BF32-101A-8BBB-00AA00300CAB}
static const GUID kIidIPictureDisp = { 0x7BF80981, 0xBF32, 0x101A, { 0x8B, 0xBB, 0x00, 0xAA, 0x00, 0x30, 0x0C, 0xAB } };

// ext_ConnectMode / ext_DisconnectMode values (Extensibility type library)
enum ExtConnectMode
{
    ext_cm_AfterStartup = 0,
    ext_cm_Startup = 1,
    ext_cm_External = 2,
    ext_cm_CommandLine = 3,
    ext_cm_Solution = 4,
    ext_cm_UISetup = 5
};

enum ExtDisconnectMode
{
    ext_dm_HostShutdown = 0,
    ext_dm_UserClosed = 1,
    ext_dm_UISetupComplete = 2,
    ext_dm_SolutionClosed = 3
};
