// gnustl (gcc 4.6) facet templates and their instances: collate, messages, __timepunct, the punct caches
// (locale_facets.tcc, generic collate_members.cc, messages_members.h, time_members.cc).
#include "rt_facets.h"

#include <locale.h>
#include <time.h>
#include <wchar.h>

namespace zamf_rt {

// 00370590
void __num_base::_S_format_float(const ios_base& io, char* fptr, char mod) throw()
{
    ios_base::fmtflags flags = io.flags();
    *fptr++ = '%';
    if (flags & ios_base::showpos)
        *fptr++ = '+';
    if (flags & ios_base::showpoint)
        *fptr++ = '#';

    // always, as per DR 231
    *fptr++ = '.';
    *fptr++ = '*';

    if (mod)
        *fptr++ = mod;
    ios_base::fmtflags fltfield = flags & ios_base::floatfield;
    // no C99 'a' format in this build
    if (fltfield == ios_base::fixed)
        *fptr++ = 'f';
    else if (fltfield == ios_base::scientific)
        *fptr++ = (flags & ios_base::uppercase) ? 'E' : 'e';
    else
        *fptr++ = (flags & ios_base::uppercase) ? 'G' : 'g';
    *fptr = '\0';
}

// 0037063c
bool __verify_grouping(const char* grouping, size_t grouping_size, const string& grouping_tmp) throw()
{
    const size_t n = grouping_tmp.size() - 1;
    const size_t min = n < size_t(grouping_size - 1) ? n : size_t(grouping_size - 1);
    size_t i = n;
    bool test = true;

    // the groups must match exactly from the right ...
    for (size_t j = 0; j < min && test; --i, ++j)
        test = grouping_tmp[i] == grouping[j];
    for (; i && test; --i)
        test = grouping_tmp[i] == grouping[min];
    // ... but the first one may be shorter
    if (static_cast<signed char>(grouping[min]) > 0 && grouping_tmp[0] > grouping[min])
        test = false;
    return test;
}

// 0037225c
template <> int collate<char>::_M_compare(const char* one, const char* two) const throw()
{
    int cmp = ::strcoll(one, two);
    return (cmp >> (8 * sizeof(int) - 2)) | (cmp != 0);
}

// 00372280
template <> size_t collate<char>::_M_transform(char* to, const char* from, size_t n) const throw()
{
    return ::strxfrm(to, from, n);
}

// 00372290
template <> int collate<wchar_t>::_M_compare(const wchar_t* one, const wchar_t* two) const throw()
{
    int cmp = ::wcscoll(one, two);
    return (cmp >> (8 * sizeof(int) - 2)) | (cmp != 0);
}

// 003722b4
template <> size_t collate<wchar_t>::_M_transform(wchar_t* to, const wchar_t* from, size_t n) const throw()
{
    return ::wcsxfrm(to, from, n);
}

// 00343d28; w 0035b71c
template <class C> int collate<C>::do_compare(const C* lo1, const C* hi1, const C* lo2, const C* hi2) const
{
    // compare the zero-separated pieces one by one
    const string_type one(lo1, hi1);
    const string_type two(lo2, hi2);

    const C* p = one.c_str();
    const C* pend = one.data() + one.length();
    const C* q = two.c_str();
    const C* qend = two.data() + two.length();

    for (;;) {
        const int res = _M_compare(p, q);
        if (res)
            return res;

        p += char_traits<C>::length(p);
        q += char_traits<C>::length(q);
        if (p == pend && q == qend)
            return 0;
        else if (p == pend)
            return -1;
        else if (q == qend)
            return 1;

        p++;
        q++;
    }
}

// 00343e88 (catch 00343ff8); w 0035b554
template <class C> typename collate<C>::string_type collate<C>::do_transform(const C* lo, const C* hi) const
{
    string_type ret;

    const string_type str(lo, hi);
    const C* p = str.c_str();
    const C* pend = str.data() + str.length();

    size_t len = (hi - lo) * 2;
    C* c = new C[len];

    try {
        for (;;) {
            size_t res = _M_transform(c, p, len);
            if (res >= len) {
                len = res + 1;
                delete[] c, c = 0;
                c = new C[len];
                res = _M_transform(c, p, len);
            }

            ret.append(c, res);
            p += char_traits<C>::length(p);
            if (p == pend)
                break;

            p++;
            ret.push_back(C());
        }
    } catch (...) {
        delete[] c;
        throw;
    }

    delete[] c;
    return ret;
}

template <class C> long collate<C>::do_hash(const C* lo, const C* hi) const
{
    // unsigned long is 32 bits on the device
    uint32_t val = 0;
    for (; lo < hi; ++lo)
        val = *lo + ((val << 7) | (val >> (32 - 7)));
    return static_cast<int32_t>(val);
}

// 0037288c; w 003728a4
template <class C>
typename messages<C>::string_type messages<C>::do_get(catalog, int, int, const string_type& dfault) const
{
    return dfault;
}

// generic time_members.cc: _M_put formats under the facet's locale name. The Android build null-checks
// setlocale's old name: no copy and no switch when it is null, but the restore call is still made.
static size_t L_Strftime(char* s, size_t maxlen, const char* format, const struct tm* tm)
{
    return ::strftime(s, maxlen, format, tm);
}

static size_t L_Strftime(wchar_t* s, size_t maxlen, const wchar_t* format, const struct tm* tm)
{
    return ::wcsftime(s, maxlen, format, tm);
}

// 003728bc (unexpected 00372958); w 00372f10 (unexpected 00372fd8)
template <class C> void __timepunct<C>::_M_put(C* s, size_t maxlen, const C* format, const struct tm* tm) const throw()
{
    char* old = ::setlocale(LC_ALL, 0);
    char* sav = 0;
    if (old) {
        const size_t llen = ::strlen(old) + 1;
        sav = new char[llen];
        ::memcpy(sav, old, llen);
        ::setlocale(LC_ALL, _M_name_timepunct);
    }
    const size_t len = L_Strftime(s, maxlen, format, tm);
    ::setlocale(LC_ALL, sav);
    delete[] sav;
    // keep s null terminated
    if (len == 0)
        s[0] = C();
}

// the "C" names
#define L_INITIALIZE_TIMEPUNCT(C, W)                                                                              \
    if (!_M_data)                                                                                                 \
        _M_data = new __timepunct_cache<C>;                                                                       \
                                                                                                                  \
    _M_data->_M_date_format = W##"%m/%d/%y";                                                                      \
    _M_data->_M_date_era_format = W##"%m/%d/%y";                                                                  \
    _M_data->_M_time_format = W##"%H:%M:%S";                                                                      \
    _M_data->_M_time_era_format = W##"%H:%M:%S";                                                                  \
    _M_data->_M_date_time_format = W##"";                                                                         \
    _M_data->_M_date_time_era_format = W##"";                                                                     \
    _M_data->_M_am = W##"AM";                                                                                     \
    _M_data->_M_pm = W##"PM";                                                                                     \
    _M_data->_M_am_pm_format = W##"";                                                                             \
                                                                                                                  \
    _M_data->_M_day[0] = W##"Sunday";                                                                             \
    _M_data->_M_day[1] = W##"Monday";                                                                             \
    _M_data->_M_day[2] = W##"Tuesday";                                                                            \
    _M_data->_M_day[3] = W##"Wednesday";                                                                          \
    _M_data->_M_day[4] = W##"Thursday";                                                                           \
    _M_data->_M_day[5] = W##"Friday";                                                                             \
    _M_data->_M_day[6] = W##"Saturday";                                                                           \
                                                                                                                  \
    _M_data->_M_aday[0] = W##"Sun";                                                                               \
    _M_data->_M_aday[1] = W##"Mon";                                                                               \
    _M_data->_M_aday[2] = W##"Tue";                                                                               \
    _M_data->_M_aday[3] = W##"Wed";                                                                               \
    _M_data->_M_aday[4] = W##"Thu";                                                                               \
    _M_data->_M_aday[5] = W##"Fri";                                                                               \
    _M_data->_M_aday[6] = W##"Sat";                                                                               \
                                                                                                                  \
    _M_data->_M_month[0] = W##"January";                                                                          \
    _M_data->_M_month[1] = W##"February";                                                                         \
    _M_data->_M_month[2] = W##"March";                                                                            \
    _M_data->_M_month[3] = W##"April";                                                                            \
    _M_data->_M_month[4] = W##"May";                                                                              \
    _M_data->_M_month[5] = W##"June";                                                                             \
    _M_data->_M_month[6] = W##"July";                                                                             \
    _M_data->_M_month[7] = W##"August";                                                                           \
    _M_data->_M_month[8] = W##"September";                                                                        \
    _M_data->_M_month[9] = W##"October";                                                                          \
    _M_data->_M_month[10] = W##"November";                                                                        \
    _M_data->_M_month[11] = W##"December";                                                                        \
                                                                                                                  \
    _M_data->_M_amonth[0] = W##"Jan";                                                                             \
    _M_data->_M_amonth[1] = W##"Feb";                                                                             \
    _M_data->_M_amonth[2] = W##"Mar";                                                                             \
    _M_data->_M_amonth[3] = W##"Apr";                                                                             \
    _M_data->_M_amonth[4] = W##"May";                                                                             \
    _M_data->_M_amonth[5] = W##"Jun";                                                                             \
    _M_data->_M_amonth[6] = W##"Jul";                                                                             \
    _M_data->_M_amonth[7] = W##"Aug";                                                                             \
    _M_data->_M_amonth[8] = W##"Sep";                                                                             \
    _M_data->_M_amonth[9] = W##"Oct";                                                                             \
    _M_data->_M_amonth[10] = W##"Nov";                                                                            \
    _M_data->_M_amonth[11] = W##"Dec";

// 00372968
template <> void __timepunct<char>::_M_initialize_timepunct(__c_locale)
{
    L_INITIALIZE_TIMEPUNCT(char, )
}

// 00372fe8
template <> void __timepunct<wchar_t>::_M_initialize_timepunct(__c_locale)
{
    L_INITIALIZE_TIMEPUNCT(wchar_t, L)
}

#undef L_INITIALIZE_TIMEPUNCT

// 00343604 (landing pad 0034366c); w 0035ae48 (landing pad 0035aeb0)
template <class C> __timepunct<C>::~__timepunct()
{
    if (_M_name_timepunct != _S_get_c_name())
        delete[] _M_name_timepunct;
    delete _M_data;
    _S_destroy_c_locale(_M_c_locale_timepunct);
}

// the facet ids of locale-inst.cc / wlocale-inst.cc: locale::id has a trivial ctor, so their static
// initializers 000bce7c (char) and 000bcfd0 (wchar_t) only set the 12 template guard variables each
// (arm mode, start of .text); the compiler emits the same for these definitions and facets_io.cpp's.
template <class C> locale::id numpunct<C>::id;
template <class C, bool Intl> locale::id moneypunct<C, Intl>::id;
template <class C> locale::id collate<C>::id;
template <class C> locale::id messages<C>::id;
template <class C> locale::id __timepunct<C>::id;
template locale::id numpunct<char>::id;
template locale::id numpunct<wchar_t>::id;
template locale::id __timepunct<char>::id;
template locale::id __timepunct<wchar_t>::id;

template class collate<char>;
template class collate<wchar_t>;
template class collate_byname<char>;
template class collate_byname<wchar_t>;
template class messages<char>;
template class messages<wchar_t>;
template struct __timepunct_cache<char>;
template struct __timepunct_cache<wchar_t>;
template __timepunct<char>::~__timepunct();
template __timepunct<wchar_t>::~__timepunct();
template void __timepunct<char>::_M_put(char*, size_t, const char*, const struct tm*) const throw();
template void __timepunct<wchar_t>::_M_put(wchar_t*, size_t, const wchar_t*, const struct tm*) const throw();
// 00343430; w 0035ac74
template struct __numpunct_cache<char>;
template struct __numpunct_cache<wchar_t>;
// 003434b4, 00343548; w 0035acf8, 0035ad8c
template struct __moneypunct_cache<char, true>;
template struct __moneypunct_cache<char, false>;
template struct __moneypunct_cache<wchar_t, true>;
template struct __moneypunct_cache<wchar_t, false>;
template class moneypunct<char, false>;
template class moneypunct<char, true>;
template class moneypunct<wchar_t, false>;
template class moneypunct<wchar_t, true>;
template class moneypunct_byname<char, false>;
template class moneypunct_byname<char, true>;
template class moneypunct_byname<wchar_t, false>;
template class moneypunct_byname<wchar_t, true>;
template class numpunct_byname<char>;
template class numpunct_byname<wchar_t>;


// has_facet / use_facet instances (addresses in claims)
template bool has_facet<__timepunct<char>>(const locale&) throw();
template const __timepunct<char>& use_facet<__timepunct<char>>(const locale&);
template bool has_facet<__timepunct<wchar_t>>(const locale&) throw();
template const __timepunct<wchar_t>& use_facet<__timepunct<wchar_t>>(const locale&);
template bool has_facet<collate<char>>(const locale&) throw();
template const collate<char>& use_facet<collate<char>>(const locale&);
template bool has_facet<collate<wchar_t>>(const locale&) throw();
template const collate<wchar_t>& use_facet<collate<wchar_t>>(const locale&);
template bool has_facet<messages<char>>(const locale&) throw();
template const messages<char>& use_facet<messages<char>>(const locale&);
template bool has_facet<messages<wchar_t>>(const locale&) throw();
template const messages<wchar_t>& use_facet<messages<wchar_t>>(const locale&);
template bool has_facet<moneypunct<char, false>>(const locale&) throw();
template const moneypunct<char, false>& use_facet<moneypunct<char, false>>(const locale&);
template bool has_facet<moneypunct<char, true>>(const locale&) throw();
template const moneypunct<char, true>& use_facet<moneypunct<char, true>>(const locale&);
template bool has_facet<moneypunct<wchar_t, false>>(const locale&) throw();
template const moneypunct<wchar_t, false>& use_facet<moneypunct<wchar_t, false>>(const locale&);
template bool has_facet<moneypunct<wchar_t, true>>(const locale&) throw();
template const moneypunct<wchar_t, true>& use_facet<moneypunct<wchar_t, true>>(const locale&);
template bool has_facet<numpunct<char>>(const locale&) throw();
template const numpunct<char>& use_facet<numpunct<char>>(const locale&);
template bool has_facet<numpunct<wchar_t>>(const locale&) throw();
template const numpunct<wchar_t>& use_facet<numpunct<wchar_t>>(const locale&);

} // namespace zamf_rt
