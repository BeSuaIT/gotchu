#pragma once
#include <windows.h>
#include <ole2.h>
#include <oleauto.h>
#include <string>
#include <vector>
#include <stdexcept>

namespace disp {

class ComError : public std::runtime_error
{
public:
    HRESULT hr;
    ComError(HRESULT h, const std::string& message) : std::runtime_error(message), hr(h) {}
};

class Var
{
public:
    VARIANT v;
    Var() { VariantInit(&v); }
    ~Var() { VariantClear(&v); }
    Var(const Var& other) { VariantInit(&v); VariantCopy(&v, &other.v); }
    Var& operator=(const Var& other)
    {
        if (this != &other) { VariantClear(&v); VariantInit(&v); VariantCopy(&v, &other.v); }
        return *this;
    }
    Var(Var&& other) noexcept { v = other.v; VariantInit(&other.v); }
    Var& operator=(Var&& other) noexcept
    {
        if (this != &other) { VariantClear(&v); v = other.v; VariantInit(&other.v); }
        return *this;
    }

    operator VARIANT&() { return v; }
    operator const VARIANT&() const { return v; }

    void clear() { VariantClear(&v); VariantInit(&v); }
    void setLong(LONG x) { clear(); v.vt = VT_I4; v.lVal = x; }
    void setDouble(double x) { clear(); v.vt = VT_R8; v.dblVal = x; }
    void setBool(bool b) { clear(); v.vt = VT_BOOL; v.boolVal = b ? VARIANT_TRUE : VARIANT_FALSE; }
    void setBstr(const std::wstring& s) { clear(); v.vt = VT_BSTR; v.bstrVal = SysAllocStringLen(s.c_str(), (UINT)s.size()); }
    void setDispatch(IDispatch* d) { clear(); v.vt = VT_DISPATCH; v.pdispVal = d; if (d) d->AddRef(); }
    void setMissing() { clear(); v.vt = VT_ERROR; v.scode = DISP_E_PARAMNOTFOUND; }

    static Var fromLong(LONG x) { Var r; r.setLong(x); return r; }
    static Var fromDouble(double x) { Var r; r.setDouble(x); return r; }
    static Var fromBool(bool b) { Var r; r.setBool(b); return r; }
    static Var fromBstr(const std::wstring& s) { Var r; r.setBstr(s); return r; }
    static Var fromDispatch(IDispatch* d) { Var r; r.setDispatch(d); return r; }
};

DISPID resolve(IDispatch* obj, const wchar_t* name);
Var getProp(IDispatch* obj, const wchar_t* name);
void putProp(IDispatch* obj, const wchar_t* name, const Var& value);
Var call(IDispatch* obj, const wchar_t* name, const std::vector<Var>& args = std::vector<Var>());
Var invokeDirect(IDispatch* obj, DISPID dispid, WORD flags, const std::vector<Var>& args,
                 bool propertyPut = false, const Var* putValue = nullptr);

std::wstring toString(const VARIANT& value);
long toLong(const VARIANT& value);
bool toBool(const VARIANT& value);
double toDouble(const VARIANT& value);
IDispatch* asDispatch(const VARIANT& value); // con trỏ mượn (không AddRef)

} // namespace disp
