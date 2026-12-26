#include "dispatch.h"
#include "../common/util.h"
#include <olectl.h>

#ifndef DISPID_PROPERTYPUT
#define DISPID_PROPERTYPUT (-3)
#endif

namespace disp {

static std::string narrow(const wchar_t* s)
{
    return util::wideToUtf8(s);
}

DISPID resolve(IDispatch* obj, const wchar_t* name)
{
    if (!obj) throw ComError(E_POINTER, "Null IDispatch");
    DISPID dispid = 0;
    LPOLESTR names[1] = { const_cast<LPOLESTR>(name) };
    HRESULT hr = obj->GetIDsOfNames(IID_NULL, names, 1, LOCALE_USER_DEFAULT, &dispid);
    if (FAILED(hr)) throw ComError(hr, "GetIDsOfNames failed for '" + narrow(name) + "': " + util::wideToUtf8(util::hresultText(hr)));
    return dispid;
}

Var invokeDirect(IDispatch* obj, DISPID dispid, WORD flags, const std::vector<Var>& args,
                 bool propertyPut, const Var* putValue)
{
    if (!obj) throw ComError(E_POINTER, "Null IDispatch");
    std::vector<Var> reversed;
    DISPPARAMS params;
    ZeroMemory(&params, sizeof(params));
    DISPID namedPut = DISPID_PROPERTYPUT;

    if (propertyPut)
    {
        if (!putValue) throw ComError(E_INVALIDARG, "Missing put value");
        reversed.push_back(*putValue);
        params.rgvarg = &reversed[0].v;
        params.rgdispidNamedArgs = &namedPut;
        params.cArgs = 1;
        params.cNamedArgs = 1;
    }
    else if (!args.empty())
    {
        reversed.reserve(args.size());
        for (size_t i = args.size(); i > 0; i--) reversed.push_back(args[i - 1]);
        params.rgvarg = &reversed[0].v;
        params.cArgs = (UINT)reversed.size();
        params.cNamedArgs = 0;
    }

    Var result;
    EXCEPINFO excep;
    ZeroMemory(&excep, sizeof(excep));
    UINT argErr = 0;
    HRESULT hr = obj->Invoke(dispid, IID_NULL, LOCALE_USER_DEFAULT, flags, &params,
                             propertyPut ? nullptr : &result.v, &excep, &argErr);
    std::wstring description;
    if (excep.bstrDescription) description = excep.bstrDescription;
    if (excep.bstrSource) SysFreeString(excep.bstrSource);
    if (excep.bstrDescription) SysFreeString(excep.bstrDescription);
    if (excep.bstrHelpFile) SysFreeString(excep.bstrHelpFile);
    if (FAILED(hr))
    {
        std::wstring msg = description.empty() ? util::hresultText(hr) : description;
        throw ComError(hr, util::wideToUtf8(msg));
    }
    return result;
}

Var getProp(IDispatch* obj, const wchar_t* name)
{
    DISPID dispid = resolve(obj, name);
    return invokeDirect(obj, dispid, DISPATCH_PROPERTYGET, std::vector<Var>());
}

void putProp(IDispatch* obj, const wchar_t* name, const Var& value)
{
    DISPID dispid = resolve(obj, name);
    invokeDirect(obj, dispid, DISPATCH_PROPERTYPUT, std::vector<Var>(), true, &value);
}

Var call(IDispatch* obj, const wchar_t* name, const std::vector<Var>& args)
{
    DISPID dispid = resolve(obj, name);
    return invokeDirect(obj, dispid, DISPATCH_METHOD | DISPATCH_PROPERTYGET, args);
}

static std::wstring toStringRaw(const VARIANT& value)
{
    if (value.vt == VT_BSTR)
    {
        if (!value.bstrVal) return L"";
        return std::wstring(value.bstrVal, SysStringLen(value.bstrVal));
    }
    if (value.vt == VT_EMPTY || value.vt == VT_NULL) return L"";
    VARIANT copy;
    VariantInit(&copy);
    VariantCopy(&copy, &value);
    VARIANT tmp;
    VariantInit(&tmp);
    HRESULT hr = VariantChangeTypeEx(&tmp, &copy, LOCALE_INVARIANT, 0, VT_BSTR);
    VariantClear(&copy);
    if (FAILED(hr)) throw ComError(hr, "Cannot convert value to string");
    std::wstring s;
    if (tmp.bstrVal) s.assign(tmp.bstrVal, SysStringLen(tmp.bstrVal));
    VariantClear(&tmp);
    return s;
}

std::wstring toString(const VARIANT& value) { return toStringRaw(value); }

long toLong(const VARIANT& value)
{
    switch (value.vt)
    {
    case VT_I4: return value.lVal;
    case VT_I2: return value.iVal;
    case VT_UI4: return (long)value.ulVal;
    case VT_UI2: return (long)value.uiVal;
    case VT_INT: return (long)value.intVal;
    case VT_BOOL: return value.boolVal ? -1 : 0;
    default: break;
    }
    VARIANT copy;
    VariantInit(&copy);
    VariantCopy(&copy, &value);
    VARIANT tmp;
    VariantInit(&tmp);
    HRESULT hr = VariantChangeTypeEx(&tmp, &copy, LOCALE_INVARIANT, 0, VT_I4);
    VariantClear(&copy);
    if (FAILED(hr)) throw ComError(hr, "Cannot convert value to integer");
    long result = tmp.lVal;
    VariantClear(&tmp);
    return result;
}

bool toBool(const VARIANT& value)
{
    if (value.vt == VT_BOOL) return value.boolVal == VARIANT_TRUE || value.boolVal != 0;
    return toLong(value) != 0;
}

double toDouble(const VARIANT& value)
{
    switch (value.vt)
    {
    case VT_R8: return value.dblVal;
    case VT_R4: return value.fltVal;
    case VT_I4: return (double)value.lVal;
    case VT_I2: return (double)value.iVal;
    default: break;
    }
    VARIANT copy;
    VariantInit(&copy);
    VariantCopy(&copy, &value);
    VARIANT tmp;
    VariantInit(&tmp);
    HRESULT hr = VariantChangeTypeEx(&tmp, &copy, LOCALE_INVARIANT, 0, VT_R8);
    VariantClear(&copy);
    if (FAILED(hr)) throw ComError(hr, "Cannot convert value to number");
    double result = tmp.dblVal;
    VariantClear(&tmp);
    return result;
}

IDispatch* asDispatch(const VARIANT& value)
{
    if (value.vt == VT_DISPATCH) return value.pdispVal;
    if (value.vt == VT_UNKNOWN && value.punkVal)
    {
        IDispatch* d = nullptr;
        if (SUCCEEDED(value.punkVal->QueryInterface(IID_IDispatch, (void**)&d))) return d; // hiếm gặp
    }
    return nullptr;
}

} // namespace disp
