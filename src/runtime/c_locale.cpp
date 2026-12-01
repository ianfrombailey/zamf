// gnustl (gcc 4.6) config/locale/generic/c_locale.cc: the "C" only locale model.
#include "rt_locale.h"
#include <float.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>

namespace zamf_rt {

// saves the current setlocale name and switches to "C"; null when there is none.
static char* L_SaveAndSetC()
{
    char* sav = 0;
    const char* old = ::setlocale(LC_ALL, 0);
    if (old) {
        const size_t len = ::strlen(old) + 1;
        sav = new char[len];
        ::memcpy(sav, old, len);
        ::setlocale(LC_ALL, "C");
    }
    return sav;
}

// 00334b74
template <> void __convert_to_v(const char* s, float& v, _Ios_Iostate& err, const __c_locale&) throw()
{
    // assumes s is formatted for the "C" locale.
    char* sav = L_SaveAndSetC();
    char* sanity;
    const double d = ::strtod(s, &sanity);
    v = static_cast<float>(d);
    if (sanity == s || *sanity != '\0') {
        v = 0.0f;
        err = _S_failbit;
    } else if ((d < 0 ? -d : d) > FLT_MAX || v == __builtin_huge_valf() || v == -__builtin_huge_valf()) {
        if (v > 0.0f)
            v = FLT_MAX;
        else
            v = -FLT_MAX;
        err = _S_failbit;
    }
    ::setlocale(LC_ALL, sav);
    delete[] sav;
}

// 00334cdc
template <> void __convert_to_v(const char* s, double& v, _Ios_Iostate& err, const __c_locale&) throw()
{
    char* sav = L_SaveAndSetC();
    char* sanity;
    v = ::strtod(s, &sanity);
    if (sanity == s || *sanity != '\0') {
        v = 0.0;
        err = _S_failbit;
    } else if (v == __builtin_huge_val() || v == -__builtin_huge_val()) {
        if (v > 0.0)
            v = DBL_MAX;
        else
            v = -DBL_MAX;
        err = _S_failbit;
    }
    ::setlocale(LC_ALL, sav);
    delete[] sav;
}

// 00334e10
template <> void __convert_to_v(const char* s, long double& v, _Ios_Iostate& err, const __c_locale&) throw()
{
    char* sav = L_SaveAndSetC();
    // no strtold here: sscanf it.
    const int r = ::sscanf(s, "%Lf", &v);
    if (!r || r == EOF) {
        v = 0.0l;
        err = _S_failbit;
    } else if (v == __builtin_huge_vall() || v == -__builtin_huge_vall()) {
        if (v > 0.0l)
            v = LDBL_MAX;
        else
            v = -LDBL_MAX;
        err = _S_failbit;
    }
    ::setlocale(LC_ALL, sav);
    delete[] sav;
}

// 00334f70
void locale::facet::_S_create_c_locale(__c_locale& cloc, const char* s, __c_locale)
{
    cloc = 0;
    if (::strcmp(s, "C"))
        __throw_runtime_error("locale::facet::_S_create_c_locale name not valid");
}

// 00334fac
void locale::facet::_S_destroy_c_locale(__c_locale& cloc)
{
    cloc = 0;
}

// 00334fb8
__c_locale locale::facet::_S_clone_c_locale(__c_locale&) throw()
{
    return __c_locale();
}

// 00334fc0
__c_locale locale::facet::_S_lc_ctype_c_locale(__c_locale, const char*)
{
    return __c_locale();
}

} // namespace zamf_rt
