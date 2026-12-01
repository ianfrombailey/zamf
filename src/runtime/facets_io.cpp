// gnustl (gcc 4.6) locale_facets.tcc: num_get, num_put and the numpunct cache, instantiated for char and wchar_t
// (locale-inst.cc / wlocale-inst.cc).
#include "rt_facets_io.h"

#include <alloca.h>
#include <limits>
#include <locale.h>
#include <stdarg.h>
#include <stdio.h>
#include <type_traits>

namespace zamf_rt {

// 00344060 (c_locale.h, generic, built without C99): sprintf in the "C" numeric locale; the size is not used.
static int __convert_from_v(const __c_locale&, char* out, const int, const char* fmt, ...)
{
    char* old = setlocale(LC_NUMERIC, nullptr);
    char* sav = nullptr;
    if (strcmp(old, "C")) {
        const size_t len = strlen(old) + 1;
        sav = new char[len];
        memcpy(sav, old, len);
        setlocale(LC_NUMERIC, "C");
    }

    va_list args;
    va_start(args, fmt);
    const int ret = vsprintf(out, fmt, args);
    va_end(args);

    if (sav) {
        setlocale(LC_NUMERIC, sav);
        delete[] sav;
    }
    return ret;
}

template <class C> static ostreambuf_iterator<C> __write(ostreambuf_iterator<C> s, const C* ws, int len)
{
    s._M_put(ws, len);
    return s;
}

// __numpunct_cache / __use_cache

template <class C> const __numpunct_cache<C>* __use_cache<__numpunct_cache<C>>::operator()(const locale& loc) const
{
    const size_t i = numpunct<C>::id._M_id();
    const locale::facet** caches = loc._M_impl->_M_caches;
    if (!caches[i]) {
        __numpunct_cache<C>* tmp = nullptr;
        try {
            tmp = new __numpunct_cache<C>;
            tmp->_M_cache(loc);
        } catch (...) {
            delete tmp;
            throw;
        }
        loc._M_impl->_M_install_cache(tmp, i);
    }
    return static_cast<const __numpunct_cache<C>*>(caches[i]);
}

template <class C> void __numpunct_cache<C>::_M_cache(const locale& loc)
{
    _M_allocated = true;

    const numpunct<C>& np = use_facet<numpunct<C>>(loc);

    char* grouping = nullptr;
    C* truename = nullptr;
    C* falsename = nullptr;
    try {
        _M_grouping_size = np.do_grouping().size();
        grouping = new char[_M_grouping_size];
        np.do_grouping().copy(grouping, _M_grouping_size);
        _M_grouping = grouping;
        _M_use_grouping = (_M_grouping_size && static_cast<signed char>(_M_grouping[0]) > 0 &&
            (_M_grouping[0] != std::numeric_limits<char>::max()));

        _M_truename_size = np.do_truename().size();
        truename = new C[_M_truename_size];
        np.do_truename().copy(truename, _M_truename_size);
        _M_truename = truename;

        _M_falsename_size = np.do_falsename().size();
        falsename = new C[_M_falsename_size];
        np.do_falsename().copy(falsename, _M_falsename_size);
        _M_falsename = falsename;

        _M_decimal_point = np.do_decimal_point();
        _M_thousands_sep = np.do_thousands_sep();

        const ctype<C>& ct = use_facet<ctype<C>>(loc);
        ct.widen(__num_base::_S_atoms_out, __num_base::_S_atoms_out + __num_base::_S_oend, _M_atoms_out);
        ct.widen(__num_base::_S_atoms_in, __num_base::_S_atoms_in + __num_base::_S_iend, _M_atoms_in);
    } catch (...) {
        delete[] grouping;
        delete[] truename;
        delete[] falsename;
        throw;
    }
}

// num_get

template <class C, class I> locale::id num_get<C, I>::id;

template <class C, class I>
I num_get<C, I>::_M_extract_float(I beg, I end, ios_base& io, ios_base::iostate& err, string& xtrc) const
{
    typedef char_traits<C> traits_type;
    typedef __numpunct_cache<C> cache_type;
    __use_cache<cache_type> uc;
    const locale& loc = io._M_getloc();
    const cache_type* lc = uc(loc);
    const C* lit = lc->_M_atoms_in;
    char_type c = char_type();

    bool testeof = beg == end;

    // the sign
    if (!testeof) {
        c = *beg;
        const bool plus = c == lit[__num_base::_S_iplus];
        if ((plus || c == lit[__num_base::_S_iminus]) && !(lc->_M_use_grouping && c == lc->_M_thousands_sep) &&
            !(c == lc->_M_decimal_point)) {
            xtrc += plus ? '+' : '-';
            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }
    }

    // leading zeros
    bool found_mantissa = false;
    int sep_pos = 0;
    while (!testeof) {
        if ((lc->_M_use_grouping && c == lc->_M_thousands_sep) || c == lc->_M_decimal_point)
            break;
        else if (c == lit[__num_base::_S_izero]) {
            if (!found_mantissa) {
                xtrc += '0';
                found_mantissa = true;
            }
            ++sep_pos;

            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        } else
            break;
    }

    // the digits, decimal point and exponent
    bool found_dec = false;
    bool found_sci = false;
    string found_grouping;
    if (lc->_M_use_grouping)
        found_grouping.reserve(32);
    const char_type* lit_zero = lit + __num_base::_S_izero;

    if (!lc->_M_allocated)
        // the "C" locale
        while (!testeof) {
            const int digit = this->_M_find(lit_zero, 10, c);
            if (digit != -1) {
                xtrc += '0' + digit;
                found_mantissa = true;
            } else if (c == lc->_M_decimal_point && !found_dec && !found_sci) {
                xtrc += '.';
                found_dec = true;
            } else if ((c == lit[__num_base::_S_ie] || c == lit[__num_base::_S_iE]) && !found_sci && found_mantissa) {
                xtrc += 'e';
                found_sci = true;

                // the exponent's optional sign
                if (++beg != end) {
                    c = *beg;
                    const bool plus = c == lit[__num_base::_S_iplus];
                    if (plus || c == lit[__num_base::_S_iminus])
                        xtrc += plus ? '+' : '-';
                    else
                        continue;
                } else {
                    testeof = true;
                    break;
                }
            } else
                break;

            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }
    else
        while (!testeof) {
            // thousands separators and the decimal point first (22.2.2.1.2 p8-9)
            if (lc->_M_use_grouping && c == lc->_M_thousands_sep) {
                if (!found_dec && !found_sci) {
                    // no separator first, and no two in a row
                    if (sep_pos) {
                        found_grouping += static_cast<char>(sep_pos);
                        sep_pos = 0;
                    } else {
                        // __convert_to_v then fails
                        xtrc.erase();
                        break;
                    }
                } else
                    break;
            } else if (c == lc->_M_decimal_point) {
                if (!found_dec && !found_sci) {
                    // grouping only counts once a separator was seen
                    if (found_grouping.size())
                        found_grouping += static_cast<char>(sep_pos);
                    xtrc += '.';
                    found_dec = true;
                } else
                    break;
            } else {
                const char_type* q = traits_type::find(lit_zero, 10, c);
                if (q) {
                    xtrc += '0' + (q - lit_zero);
                    found_mantissa = true;
                    ++sep_pos;
                } else if ((c == lit[__num_base::_S_ie] || c == lit[__num_base::_S_iE]) && !found_sci &&
                    found_mantissa) {
                    if (found_grouping.size() && !found_dec)
                        found_grouping += static_cast<char>(sep_pos);
                    xtrc += 'e';
                    found_sci = true;

                    if (++beg != end) {
                        c = *beg;
                        const bool plus = c == lit[__num_base::_S_iplus];
                        if ((plus || c == lit[__num_base::_S_iminus]) &&
                            !(lc->_M_use_grouping && c == lc->_M_thousands_sep) && !(c == lc->_M_decimal_point))
                            xtrc += plus ? '+' : '-';
                        else
                            continue;
                    } else {
                        testeof = true;
                        break;
                    }
                } else
                    break;
            }

            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }

    // the grouping must match numpunct's
    if (found_grouping.size()) {
        if (!found_dec && !found_sci)
            found_grouping += static_cast<char>(sep_pos);

        if (!__verify_grouping(lc->_M_grouping, lc->_M_grouping_size, found_grouping))
            err = ios_base::failbit;
    }

    return beg;
}

template <class C, class I>
template <typename V>
I num_get<C, I>::_M_extract_int(I beg, I end, ios_base& io, ios_base::iostate& err, V& v) const
{
    typedef char_traits<C> traits_type;
    typedef typename std::make_unsigned<V>::type unsigned_type;
    typedef __numpunct_cache<C> cache_type;
    __use_cache<cache_type> uc;
    const locale& loc = io._M_getloc();
    const cache_type* lc = uc(loc);
    const C* lit = lc->_M_atoms_in;
    char_type c = char_type();

    // with no basefield, the input chooses the base
    const ios_base::fmtflags basefield = io.flags() & ios_base::basefield;
    const bool oct = basefield == ios_base::oct;
    int base = oct ? 8 : (basefield == ios_base::hex ? 16 : 10);

    bool testeof = beg == end;

    // the sign
    bool negative = false;
    if (!testeof) {
        c = *beg;
        negative = c == lit[__num_base::_S_iminus];
        if ((negative || c == lit[__num_base::_S_iplus]) && !(lc->_M_use_grouping && c == lc->_M_thousands_sep) &&
            !(c == lc->_M_decimal_point)) {
            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }
    }

    // leading zeros and the 0 / 0x prefixes
    bool found_zero = false;
    int sep_pos = 0;
    while (!testeof) {
        if ((lc->_M_use_grouping && c == lc->_M_thousands_sep) || c == lc->_M_decimal_point)
            break;
        else if (c == lit[__num_base::_S_izero] && (!found_zero || base == 10)) {
            found_zero = true;
            ++sep_pos;
            if (basefield == 0)
                base = 8;
            if (base == 8)
                sep_pos = 0;
        } else if (found_zero && (c == lit[__num_base::_S_ix] || c == lit[__num_base::_S_iX])) {
            if (basefield == 0)
                base = 16;
            if (base == 16) {
                found_zero = false;
                sep_pos = 0;
            } else
                break;
        } else
            break;

        if (++beg != end) {
            c = *beg;
            if (!found_zero)
                break;
        } else
            testeof = true;
    }

    // only the base's digits from here (hex takes both cases)
    const size_t len = (base == 16 ? __num_base::_S_iend - __num_base::_S_izero : base);

    string found_grouping;
    if (lc->_M_use_grouping)
        found_grouping.reserve(32);
    bool testfail = false;
    bool testoverflow = false;
    const unsigned_type max = (negative && std::numeric_limits<V>::is_signed) ?
        -static_cast<unsigned_type>(std::numeric_limits<V>::min()) :
        static_cast<unsigned_type>(std::numeric_limits<V>::max());
    const unsigned_type smax = max / base;
    unsigned_type result = 0;
    int digit = 0;
    const char_type* lit_zero = lit + __num_base::_S_izero;

    if (!lc->_M_allocated)
        // the "C" locale
        while (!testeof) {
            digit = this->_M_find(lit_zero, len, c);
            if (digit == -1)
                break;

            if (result > smax)
                testoverflow = true;
            else {
                result *= base;
                testoverflow |= result > max - digit;
                result += digit;
                ++sep_pos;
            }

            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }
    else
        while (!testeof) {
            if (lc->_M_use_grouping && c == lc->_M_thousands_sep) {
                // no separator first, and no two in a row
                if (sep_pos) {
                    found_grouping += static_cast<char>(sep_pos);
                    sep_pos = 0;
                } else {
                    testfail = true;
                    break;
                }
            } else if (c == lc->_M_decimal_point)
                break;
            else {
                const char_type* q = traits_type::find(lit_zero, len, c);
                if (!q)
                    break;

                digit = q - lit_zero;
                if (digit > 15)
                    digit -= 6;
                if (result > smax)
                    testoverflow = true;
                else {
                    result *= base;
                    testoverflow |= result > max - digit;
                    result += digit;
                    ++sep_pos;
                }
            }

            if (++beg != end)
                c = *beg;
            else
                testeof = true;
        }

    // the grouping must match numpunct's
    if (found_grouping.size()) {
        found_grouping += static_cast<char>(sep_pos);

        if (!__verify_grouping(lc->_M_grouping, lc->_M_grouping_size, found_grouping))
            err = ios_base::failbit;
    }

    // lwg 23: no digits fails with 0, an overflow fails with the limit
    if ((!sep_pos && !found_zero && !found_grouping.size()) || testfail) {
        v = 0;
        err = ios_base::failbit;
    } else if (testoverflow) {
        if (negative && std::numeric_limits<V>::is_signed)
            v = std::numeric_limits<V>::min();
        else
            v = std::numeric_limits<V>::max();
        err = ios_base::failbit;
    } else
        v = negative ? -result : result;

    if (testeof)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I num_get<C, I>::do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, bool& v) const
{
    if (!(io.flags() & ios_base::boolalpha)) {
        // as a long, but not through do_get(long), which a derived class may change
        long l = -1;
        beg = _M_extract_int(beg, end, io, err, l);
        if (l == 0 || l == 1)
            v = bool(l);
        else {
            // lwg 23
            v = true;
            err = ios_base::failbit;
            if (beg == end)
                err |= ios_base::eofbit;
        }
    } else {
        // as the true and false names
        typedef __numpunct_cache<C> cache_type;
        __use_cache<cache_type> uc;
        const locale& loc = io._M_getloc();
        const cache_type* lc = uc(loc);

        bool testf = true;
        bool testt = true;
        bool donef = lc->_M_falsename_size == 0;
        bool donet = lc->_M_truename_size == 0;
        bool testeof = false;
        size_t n = 0;
        while (!donef || !donet) {
            if (beg == end) {
                testeof = true;
                break;
            }

            const char_type c = *beg;

            if (!donef)
                testf = c == lc->_M_falsename[n];

            if (!testf && donet)
                break;

            if (!donet)
                testt = c == lc->_M_truename[n];

            if (!testt && donef)
                break;

            if (!testt && !testf)
                break;

            ++n;
            ++beg;

            donef = !testf || n >= lc->_M_falsename_size;
            donet = !testt || n >= lc->_M_truename_size;
        }
        if (testf && n == lc->_M_falsename_size && n) {
            v = false;
            if (testt && n == lc->_M_truename_size)
                err = ios_base::failbit;
            else
                err = testeof ? ios_base::eofbit : ios_base::goodbit;
        } else if (testt && n == lc->_M_truename_size && n) {
            v = true;
            err = testeof ? ios_base::eofbit : ios_base::goodbit;
        } else {
            // lwg 23
            v = false;
            err = ios_base::failbit;
            if (testeof)
                err |= ios_base::eofbit;
        }
    }
    return beg;
}

template <class C, class I>
I num_get<C, I>::do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, float& v) const
{
    string xtrc;
    xtrc.reserve(32);
    beg = _M_extract_float(beg, end, io, err, xtrc);
    _Ios_Iostate e = static_cast<_Ios_Iostate>(err);
    __convert_to_v(xtrc.c_str(), v, e, locale::facet::_S_get_c_locale());
    err = e;
    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I num_get<C, I>::do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, double& v) const
{
    string xtrc;
    xtrc.reserve(32);
    beg = _M_extract_float(beg, end, io, err, xtrc);
    _Ios_Iostate e = static_cast<_Ios_Iostate>(err);
    __convert_to_v(xtrc.c_str(), v, e, locale::facet::_S_get_c_locale());
    err = e;
    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I num_get<C, I>::do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, long double& v) const
{
    string xtrc;
    xtrc.reserve(32);
    beg = _M_extract_float(beg, end, io, err, xtrc);
    _Ios_Iostate e = static_cast<_Ios_Iostate>(err);
    __convert_to_v(xtrc.c_str(), v, e, locale::facet::_S_get_c_locale());
    err = e;
    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

// a pointer is read as hex.
template <class C, class I>
I num_get<C, I>::do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, void*& v) const
{
    typedef ios_base::fmtflags fmtflags;
    const fmtflags fmt = io.flags();
    io.flags((fmt & ~ios_base::basefield) | ios_base::hex);

    typedef typename std::conditional<(sizeof(void*) <= sizeof(unsigned long)), unsigned long,
        unsigned long long>::type uintptr_type;

    uintptr_type ul;
    beg = _M_extract_int(beg, end, io, err, ul);

    io.flags(fmt);

    v = reinterpret_cast<void*>(ul);
    return beg;
}

// num_put

template <class C, class O> locale::id num_put<C, O>::id;

template <class C, class O>
void num_put<C, O>::_M_pad(C fill, streamsize w, ios_base& io, C* new_, const C* cs, int& len) const
{
    // stage 3
    __pad<C>::_S_pad(io, fill, new_, cs, w, len);
    len = static_cast<int>(w);
}

template <class C, class V> int __int_to_char(C* bufend, V v, const C* lit, ios_base::fmtflags flags, bool dec)
{
    C* buf = bufend;
    if (dec) {
        do {
            *--buf = lit[(v % 10) + __num_base::_S_odigits];
            v /= 10;
        } while (v != 0);
    } else if ((flags & ios_base::basefield) == ios_base::oct) {
        do {
            *--buf = lit[(v & 0x7) + __num_base::_S_odigits];
            v >>= 3;
        } while (v != 0);
    } else {
        const bool uppercase = flags & ios_base::uppercase;
        const int case_offset = uppercase ? __num_base::_S_oudigits : __num_base::_S_odigits;
        do {
            *--buf = lit[(v & 0xf) + case_offset];
            v >>= 4;
        } while (v != 0);
    }
    return bufend - buf;
}

template <class C, class O>
void num_put<C, O>::_M_group_int(const char* grouping, size_t grouping_size, C sep, ios_base&, C* new_, C* cs,
    int& len) const
{
    C* p = __add_grouping(new_, sep, grouping, grouping_size, cs, cs + len);
    len = p - new_;
}

template <class C, class O>
template <typename V>
O num_put<C, O>::_M_insert_int(O s, ios_base& io, C fill, V v) const
{
    typedef typename std::make_unsigned<V>::type unsigned_type;
    typedef __numpunct_cache<C> cache_type;
    __use_cache<cache_type> uc;
    const locale& loc = io._M_getloc();
    const cache_type* lc = uc(loc);
    const C* lit = lc->_M_atoms_out;
    const ios_base::fmtflags flags = io.flags();

    // room for hex, decimal and octal
    const int ilen = 5 * sizeof(V);
    C* cs = static_cast<C*>(alloca(sizeof(C) * ilen));

    // stage 1: the digits, right justified
    const ios_base::fmtflags basefield = flags & ios_base::basefield;
    const bool dec = (basefield != ios_base::oct && basefield != ios_base::hex);
    const unsigned_type u = ((v > 0 || !dec) ? unsigned_type(v) : -unsigned_type(v));
    int len = __int_to_char(cs + ilen, u, lit, flags, dec);
    cs += ilen - len;

    // grouping, with room for the base or sign in front
    if (lc->_M_use_grouping) {
        C* cs2 = static_cast<C*>(alloca(sizeof(C) * (len + 1) * 2));
        _M_group_int(lc->_M_grouping, lc->_M_grouping_size, lc->_M_thousands_sep, io, cs2 + 2, cs, len);
        cs = cs2 + 2;
    }

    // the sign or the base prefix
    if (dec) {
        if (v >= 0) {
            if (bool(flags & ios_base::showpos) && std::numeric_limits<V>::is_signed)
                *--cs = lit[__num_base::_S_oplus], ++len;
        } else
            *--cs = lit[__num_base::_S_ominus], ++len;
    } else if (bool(flags & ios_base::showbase) && v) {
        if (basefield == ios_base::oct)
            *--cs = lit[__num_base::_S_odigits], ++len;
        else {
            // 0x or 0X
            const bool uppercase = flags & ios_base::uppercase;
            *--cs = lit[__num_base::_S_ox + uppercase];
            *--cs = lit[__num_base::_S_odigits];
            len += 2;
        }
    }

    // pad
    const streamsize w = io.width();
    if (w > static_cast<streamsize>(len)) {
        C* cs3 = static_cast<C*>(alloca(sizeof(C) * w));
        _M_pad(fill, w, io, cs3, cs, len);
        cs = cs3;
    }
    io.width(0);

    // stage 4
    return __write(s, cs, len);
}

// lwg 282: the fraction is copied after the grouped integer part.
template <class C, class O>
void num_put<C, O>::_M_group_float(const char* grouping, size_t grouping_size, C sep, const C* p, C* new_, C* cs,
    int& len) const
{
    const int declen = p ? p - cs : len;
    C* p2 = __add_grouping(new_, sep, grouping, grouping_size, cs, cs + declen);

    int newlen = p2 - new_;
    if (p) {
        char_traits<C>::copy(p2, p, len - declen);
        newlen += len - declen;
    }
    len = newlen;
}

template <class C, class O>
template <typename V>
O num_put<C, O>::_M_insert_float(O s, ios_base& io, C fill, char mod, V v) const
{
    typedef __numpunct_cache<C> cache_type;
    __use_cache<cache_type> uc;
    const locale& loc = io._M_getloc();
    const cache_type* lc = uc(loc);

    // the default precision when out of range
    const streamsize prec = io.precision() < 0 ? 6 : io.precision();

    const int max_digits = std::numeric_limits<V>::digits10;

    // stage 1
    int len;
    char fbuf[16];
    __num_base::_S_format_float(io, fbuf, mod);

    // fixed needs up to max_exp + 1 integer digits, prec fraction digits and sign, point and nul
    const bool fixed = io.flags() & ios_base::fixed;
    const int max_exp = std::numeric_limits<V>::max_exponent10;
    const int cs_size = fixed ? max_exp + prec + 4 : max_digits * 2 + prec;
    char* cs = static_cast<char*>(alloca(cs_size));
    len = __convert_from_v(locale::facet::_S_get_c_locale(), cs, 0, fbuf, prec, v);

    // stage 2: widen, with numpunct's decimal point and grouping
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    C* ws = static_cast<C*>(alloca(sizeof(C) * len));
    ct.widen(cs, cs + len, ws);

    C* wp = nullptr;
    const char* p = char_traits<char>::find(cs, len, '.');
    if (p) {
        wp = ws + (p - cs);
        *wp = lc->_M_decimal_point;
    }

    // no grouping for things like 2e20
    if (lc->_M_use_grouping &&
        (wp || len < 3 || (cs[1] <= '9' && cs[2] <= '9' && cs[1] >= '0' && cs[2] >= '0'))) {
        C* ws2 = static_cast<C*>(alloca(sizeof(C) * len * 2));

        streamsize off = 0;
        if (cs[0] == '-' || cs[0] == '+') {
            off = 1;
            ws2[0] = ws[0];
            len -= 1;
        }

        _M_group_float(lc->_M_grouping, lc->_M_grouping_size, lc->_M_thousands_sep, wp, ws2 + off, ws + off, len);
        len += off;

        ws = ws2;
    }

    // pad
    const streamsize w = io.width();
    if (w > static_cast<streamsize>(len)) {
        C* ws3 = static_cast<C*>(alloca(sizeof(C) * w));
        _M_pad(fill, w, io, ws3, ws, len);
        ws = ws3;
    }
    io.width(0);

    // stage 4
    return __write(s, ws, len);
}

template <class C, class O> O num_put<C, O>::do_put(iter_type s, ios_base& io, char_type fill, bool v) const
{
    const ios_base::fmtflags flags = io.flags();
    if ((flags & ios_base::boolalpha) == 0) {
        const long l = v;
        s = _M_insert_int(s, io, fill, l);
    } else {
        typedef __numpunct_cache<C> cache_type;
        __use_cache<cache_type> uc;
        const locale& loc = io._M_getloc();
        const cache_type* lc = uc(loc);

        const C* name = v ? lc->_M_truename : lc->_M_falsename;
        int len = v ? lc->_M_truename_size : lc->_M_falsename_size;

        const streamsize w = io.width();
        if (w > static_cast<streamsize>(len)) {
            const streamsize plen = w - len;
            C* ps = static_cast<C*>(alloca(sizeof(C) * plen));

            char_traits<C>::assign(ps, plen, fill);
            io.width(0);

            if ((flags & ios_base::adjustfield) == ios_base::left) {
                s = __write(s, name, len);
                s = __write(s, ps, plen);
            } else {
                s = __write(s, ps, plen);
                s = __write(s, name, len);
            }
            return s;
        }
        io.width(0);
        s = __write(s, name, len);
    }
    return s;
}

template <class C, class O> O num_put<C, O>::do_put(iter_type s, ios_base& io, char_type fill, double v) const
{
    return _M_insert_float(s, io, fill, char(), v);
}

template <class C, class O> O num_put<C, O>::do_put(iter_type s, ios_base& io, char_type fill, long double v) const
{
    return _M_insert_float(s, io, fill, 'L', v);
}

// a pointer is written as 0x hex.
template <class C, class O> O num_put<C, O>::do_put(iter_type s, ios_base& io, char_type fill, const void* v) const
{
    const ios_base::fmtflags flags = io.flags();
    const ios_base::fmtflags fmt = ~(ios_base::basefield | ios_base::uppercase);
    io.flags((flags & fmt) | (ios_base::hex | ios_base::showbase));

    typedef typename std::conditional<(sizeof(const void*) <= sizeof(unsigned long)), unsigned long,
        unsigned long long>::type uintptr_type;

    s = _M_insert_int(s, io, fill, reinterpret_cast<uintptr_type>(v));
    io.flags(flags);
    return s;
}

// __pad: padding after the sign or 0x for internal adjustment.
template <class C>
void __pad<C>::_S_pad(ios_base& io, C fill, C* news, const C* olds, streamsize newlen, streamsize oldlen)
{
    typedef char_traits<C> traits;
    const size_t plen = static_cast<size_t>(newlen - oldlen);
    const ios_base::fmtflags adjust = io.flags() & ios_base::adjustfield;

    // padding last
    if (adjust == ios_base::left) {
        traits::copy(news, olds, oldlen);
        traits::assign(news + oldlen, plen, fill);
        return;
    }

    size_t mod = 0;
    if (adjust == ios_base::internal) {
        const locale& loc = io._M_getloc();
        const ctype<C>& ct = use_facet<ctype<C>>(loc);

        if (ct.widen('-') == olds[0] || ct.widen('+') == olds[0]) {
            news[0] = olds[0];
            mod = 1;
            ++news;
        } else if (ct.widen('0') == olds[0] && oldlen > 1 && (ct.widen('x') == olds[1] || ct.widen('X') == olds[1])) {
            news[0] = olds[0];
            news[1] = olds[1];
            mod = 2;
            news += 2;
        }
        // else padding first
    }
    traits::assign(news, plen, fill);
    traits::copy(news + plen, olds + mod, oldlen - mod);
}

template <class C> C* __add_grouping(C* s, C sep, const char* gbeg, size_t gsize, const C* first, const C* last)
{
    size_t idx = 0;
    size_t ctr = 0;

    while (last - first > gbeg[idx] && static_cast<signed char>(gbeg[idx]) > 0 &&
        gbeg[idx] != std::numeric_limits<char>::max()) {
        last -= gbeg[idx];
        idx < gsize - 1 ? ++idx : ++ctr;
    }

    while (first != last)
        *s++ = *first++;

    while (ctr--) {
        *s++ = sep;
        for (char i = gbeg[idx]; i > 0; --i)
            *s++ = *first++;
    }

    while (idx--) {
        *s++ = sep;
        for (char i = gbeg[idx]; i > 0; --i)
            *s++ = *first++;
    }

    return s;
}

// __moneypunct_cache / __use_cache

template <class C, bool Intl>
const __moneypunct_cache<C, Intl>* __use_cache<__moneypunct_cache<C, Intl>>::operator()(const locale& loc) const
{
    const size_t i = moneypunct<C, Intl>::id._M_id();
    const locale::facet** caches = loc._M_impl->_M_caches;
    if (!caches[i]) {
        __moneypunct_cache<C, Intl>* tmp = nullptr;
        try {
            tmp = new __moneypunct_cache<C, Intl>;
            tmp->_M_cache(loc);
        } catch (...) {
            delete tmp;
            throw;
        }
        loc._M_impl->_M_install_cache(tmp, i);
    }
    return static_cast<const __moneypunct_cache<C, Intl>*>(caches[i]);
}

// the public moneypunct members are inline calls of these virtuals.
template <class C, bool Intl> void __moneypunct_cache<C, Intl>::_M_cache(const locale& loc)
{
    _M_allocated = true;

    const moneypunct<C, Intl>& mp = use_facet<moneypunct<C, Intl>>(loc);

    char* grouping = nullptr;
    C* curr_symbol = nullptr;
    C* positive_sign = nullptr;
    C* negative_sign = nullptr;
    try {
        _M_grouping_size = mp.do_grouping().size();
        grouping = new char[_M_grouping_size];
        mp.do_grouping().copy(grouping, _M_grouping_size);
        _M_grouping = grouping;
        _M_use_grouping = (_M_grouping_size && static_cast<signed char>(_M_grouping[0]) > 0 &&
            (_M_grouping[0] != std::numeric_limits<char>::max()));

        _M_decimal_point = mp.do_decimal_point();
        _M_thousands_sep = mp.do_thousands_sep();
        _M_frac_digits = mp.do_frac_digits();

        _M_curr_symbol_size = mp.do_curr_symbol().size();
        curr_symbol = new C[_M_curr_symbol_size];
        mp.do_curr_symbol().copy(curr_symbol, _M_curr_symbol_size);
        _M_curr_symbol = curr_symbol;

        _M_positive_sign_size = mp.do_positive_sign().size();
        positive_sign = new C[_M_positive_sign_size];
        mp.do_positive_sign().copy(positive_sign, _M_positive_sign_size);
        _M_positive_sign = positive_sign;

        _M_negative_sign_size = mp.do_negative_sign().size();
        negative_sign = new C[_M_negative_sign_size];
        mp.do_negative_sign().copy(negative_sign, _M_negative_sign_size);
        _M_negative_sign = negative_sign;

        _M_pos_format = mp.do_pos_format();
        _M_neg_format = mp.do_neg_format();

        const ctype<C>& ct = use_facet<ctype<C>>(loc);
        ct.widen(money_base::_S_atoms, money_base::_S_atoms + money_base::_S_end, _M_atoms);
    } catch (...) {
        delete[] grouping;
        delete[] curr_symbol;
        delete[] positive_sign;
        delete[] negative_sign;
        throw;
    }
}

// money_get

template <class C, class I> locale::id money_get<C, I>::id;

// the units as digits, with '-' in front when negative; read by the negative format.
template <class C, class I>
template <bool Intl>
I money_get<C, I>::_M_extract(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err,
    string& units) const
{
    typedef char_traits<C> traits_type;
    typedef typename string_type::size_type size_type;
    typedef money_base::part part;
    typedef __moneypunct_cache<C, Intl> cache_type;

    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    __use_cache<cache_type> uc;
    const cache_type* lc = uc(loc);
    const char_type* lit = lc->_M_atoms;

    bool negative = false;
    size_type sign_size = 0;
    const bool mandatory_sign = (lc->_M_positive_sign_size && lc->_M_negative_sign_size);
    // the grouping seen in the digits
    string grouping_tmp;
    if (lc->_M_use_grouping)
        grouping_tmp.reserve(32);
    // the last position before the decimal point
    int last_pos = 0;
    // separator positions, then fraction digits
    int n = 0;
    bool testvalid = true;
    bool testdecfound = false;

    string res;
    res.reserve(32);

    const char_type* lit_zero = lit + money_base::_S_zero;
    const money_base::pattern p = lc->_M_neg_format;
    for (int i = 0; i < 4 && testvalid; ++i) {
        const part which = static_cast<part>(p.field[i]);
        switch (which) {
        case money_base::symbol:
            // required with showbase, otherwise only consumed when more of the format follows (22.2.6.1.2 p2)
            if (io.flags() & ios_base::showbase || sign_size > 1 || i == 0 ||
                (i == 1 && (mandatory_sign || (static_cast<part>(p.field[0]) == money_base::sign) ||
                               (static_cast<part>(p.field[2]) == money_base::space))) ||
                (i == 2 && ((static_cast<part>(p.field[3]) == money_base::value) ||
                               (mandatory_sign && (static_cast<part>(p.field[3]) == money_base::sign))))) {
                const size_type len = lc->_M_curr_symbol_size;
                size_type j = 0;
                for (; beg != end && j < len && *beg == lc->_M_curr_symbol[j]; ++beg, ++j)
                    ;
                if (j != len && (j || io.flags() & ios_base::showbase))
                    testvalid = false;
            }
            break;
        case money_base::sign:
            // the sign may be missing, or longer than one character
            if (lc->_M_positive_sign_size && beg != end && *beg == lc->_M_positive_sign[0]) {
                sign_size = lc->_M_positive_sign_size;
                ++beg;
            } else if (lc->_M_negative_sign_size && beg != end && *beg == lc->_M_negative_sign[0]) {
                negative = true;
                sign_size = lc->_M_negative_sign_size;
                ++beg;
            } else if (lc->_M_positive_sign_size && !lc->_M_negative_sign_size)
                // no sign: the sign of the empty string
                negative = true;
            else if (mandatory_sign)
                testvalid = false;
            break;
        case money_base::value:
            // the digits; separators go into the grouping
            for (; beg != end; ++beg) {
                const char_type c = *beg;
                const char_type* q = traits_type::find(lit_zero, 10, c);
                if (q != 0) {
                    res += money_base::_S_atoms[q - lit];
                    ++n;
                } else if (c == lc->_M_decimal_point && !testdecfound) {
                    if (lc->_M_frac_digits <= 0)
                        break;

                    last_pos = n;
                    n = 0;
                    testdecfound = true;
                } else if (lc->_M_use_grouping && c == lc->_M_thousands_sep && !testdecfound) {
                    if (n) {
                        grouping_tmp += static_cast<char>(n);
                        n = 0;
                    } else {
                        testvalid = false;
                        break;
                    }
                } else
                    break;
            }
            if (res.empty())
                testvalid = false;
            break;
        case money_base::space:
            // at least one space
            if (beg != end && ct.is(ctype_base::space, *beg))
                ++beg;
            else
                testvalid = false;
            // fall through
        case money_base::none:
            // not at the end of the pattern
            if (i != 3)
                for (; beg != end && ct.is(ctype_base::space, *beg); ++beg)
                    ;
            break;
        }
    }

    // the rest of a long sign
    if (sign_size > 1 && testvalid) {
        const char_type* sign = negative ? lc->_M_negative_sign : lc->_M_positive_sign;
        size_type i = 1;
        for (; beg != end && i < sign_size && *beg == sign[i]; ++beg, ++i)
            ;

        if (i != sign_size)
            testvalid = false;
    }

    if (testvalid) {
        // leading zeros go
        if (res.size() > 1) {
            const size_type first = res.find_first_not_of('0');
            const bool only_zeros = first == string::npos;
            if (first)
                res.erase(0, only_zeros ? res.size() - 1 : first);
        }

        // 22.2.6.1.2 p4
        if (negative && res[0] != '0')
            res.insert(static_cast<size_type>(0), static_cast<size_type>(1), '-');

        // the grouping must match moneypunct's
        if (grouping_tmp.size()) {
            grouping_tmp += static_cast<char>(testdecfound ? last_pos : n);
            if (!__verify_grouping(lc->_M_grouping, lc->_M_grouping_size, grouping_tmp))
                err |= ios_base::failbit;
        }

        // too few fraction digits
        if (testdecfound && n != lc->_M_frac_digits)
            testvalid = false;
    }

    if (!testvalid)
        err |= ios_base::failbit;
    else
        units.swap(res);

    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I money_get<C, I>::do_get(iter_type beg, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
    long double& units) const
{
    string str;
    beg = intl ? _M_extract<true>(beg, end, io, err, str) : _M_extract<false>(beg, end, io, err, str);
    _Ios_Iostate e = static_cast<_Ios_Iostate>(err);
    __convert_to_v(str.c_str(), units, e, locale::facet::_S_get_c_locale());
    err = e;
    return beg;
}

template <class C, class I>
I money_get<C, I>::do_get(iter_type beg, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
    string_type& digits) const
{
    typedef typename string::size_type size_type;

    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    string str;
    beg = intl ? _M_extract<true>(beg, end, io, err, str) : _M_extract<false>(beg, end, io, err, str);
    const size_type len = str.size();
    if (len) {
        digits.resize(len);
        ct.widen(str.data(), str.data() + len, &digits[0]);
    }
    return beg;
}

// money_put

template <class C, class O> locale::id money_put<C, O>::id;

// the digits (a leading minus picks the negative format) set into the pattern with grouping, fraction and padding.
template <class C, class O>
template <bool Intl>
O money_put<C, O>::_M_insert(iter_type s, ios_base& io, char_type fill, const string_type& digits) const
{
    typedef typename string_type::size_type size_type;
    typedef money_base::part part;
    typedef __moneypunct_cache<C, Intl> cache_type;

    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    __use_cache<cache_type> uc;
    const cache_type* lc = uc(loc);
    const char_type* lit = lc->_M_atoms;

    const char_type* beg = digits.data();

    money_base::pattern p;
    const char_type* sign;
    size_type sign_size;
    if (!(*beg == lit[money_base::_S_minus])) {
        p = lc->_M_pos_format;
        sign = lc->_M_positive_sign;
        sign_size = lc->_M_positive_sign_size;
    } else {
        p = lc->_M_neg_format;
        sign = lc->_M_negative_sign;
        sign_size = lc->_M_negative_sign_size;
        if (digits.size())
            ++beg;
    }

    // the digits run up to the first non digit
    size_type len = ct.scan_not(ctype_base::digit, beg, beg + digits.size()) - beg;
    if (len) {
        // grouped units, the decimal point, then the fraction digits
        string_type value;
        value.reserve(2 * len);

        long paddec = len - lc->_M_frac_digits;
        if (paddec > 0) {
            if (lc->_M_frac_digits < 0)
                paddec = len;
            if (lc->_M_grouping_size) {
                value.assign(2 * paddec, char_type());
                C* vend = __add_grouping(&value[0], lc->_M_thousands_sep, lc->_M_grouping, lc->_M_grouping_size, beg,
                    beg + paddec);
                value.erase(vend - &value[0]);
            } else
                value.assign(beg, paddec);
        }

        if (lc->_M_frac_digits > 0) {
            value += lc->_M_decimal_point;
            if (paddec >= 0)
                value.append(beg + paddec, lc->_M_frac_digits);
            else {
                // zeros before too few digits
                value.append(-paddec, lit[money_base::_S_zero]);
                value.append(beg, len);
            }
        }

        const ios_base::fmtflags f = io.flags() & ios_base::adjustfield;
        len = value.size() + sign_size;
        len += ((io.flags() & ios_base::showbase) ? lc->_M_curr_symbol_size : 0);

        string_type res;
        res.reserve(2 * len);

        const size_type width = static_cast<size_type>(io.width());
        const bool testipad = (f == ios_base::internal && len < width);
        for (int i = 0; i < 4; ++i) {
            const part which = static_cast<part>(p.field[i]);
            switch (which) {
            case money_base::symbol:
                if (io.flags() & ios_base::showbase)
                    res.append(lc->_M_curr_symbol, lc->_M_curr_symbol_size);
                break;
            case money_base::sign:
                // the rest of a long sign goes at the end
                if (sign_size)
                    res += sign[0];
                break;
            case money_base::value:
                res.append(value);
                break;
            case money_base::space:
                // one space, or the internal padding
                if (testipad)
                    res.append(width - len, fill);
                else
                    res += fill;
                break;
            case money_base::none:
                if (testipad)
                    res.append(width - len, fill);
                break;
            }
        }

        if (sign_size > 1)
            res.append(sign + 1, sign_size - 1);

        len = res.size();
        if (width > len) {
            if (f == ios_base::left)
                res.append(width - len, fill);
            else
                res.insert(static_cast<size_type>(0), static_cast<size_type>(width - len), fill);
            len = width;
        }

        s = __write(s, res.data(), len);
    }
    io.width(0);
    return s;
}

// printed with "%.*Lf" and precision 0 (the build without C99 sizes the buffer from max_exponent10).
template <class C, class O>
O money_put<C, O>::do_put(iter_type s, bool intl, ios_base& io, char_type fill, long double units) const
{
    const locale loc = io.getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    const int cs_size = std::numeric_limits<long double>::max_exponent10 + 3;
    char* cs = static_cast<char*>(alloca(cs_size));
    int len = __convert_from_v(locale::facet::_S_get_c_locale(), cs, 0, "%.*Lf", 0, units);

    string_type digits(len, char_type());
    ct.widen(cs, cs + len, &digits[0]);
    return intl ? _M_insert<true>(s, io, fill, digits) : _M_insert<false>(s, io, fill, digits);
}

template <class C, class O>
O money_put<C, O>::do_put(iter_type s, bool intl, ios_base& io, char_type fill, const string_type& digits) const
{
    return intl ? _M_insert<true>(s, io, fill, digits) : _M_insert<false>(s, io, fill, digits);
}

// __timepunct's inline accessors.
template <class C> static void L_Days(const __timepunct<C>& tp, const C** out)
{
    for (int i = 0; i < 7; i++)
        out[i] = tp._M_data->_M_day[i];
}

template <class C> static void L_DaysAbbreviated(const __timepunct<C>& tp, const C** out)
{
    for (int i = 0; i < 7; i++)
        out[i] = tp._M_data->_M_aday[i];
}

template <class C> static void L_Months(const __timepunct<C>& tp, const C** out)
{
    for (int i = 0; i < 12; i++)
        out[i] = tp._M_data->_M_month[i];
}

template <class C> static void L_MonthsAbbreviated(const __timepunct<C>& tp, const C** out)
{
    for (int i = 0; i < 12; i++)
        out[i] = tp._M_data->_M_amonth[i];
}

// __timepunct_cache<C>::_S_timezones
static const char* const s_timezones[14] = {"GMT", "HST", "AKST", "PST", "MST", "CST", "EST", "AST", "NST", "CET",
    "IST", "EET", "CST", "JST"};
static const wchar_t* const s_wtimezones[14] = {L"GMT", L"HST", L"AKST", L"PST", L"MST", L"CST", L"EST", L"AST",
    L"NST", L"CET", L"IST", L"EET", L"CST", L"JST"};

static const char** L_Timezones(char)
{
    return const_cast<const char**>(s_timezones);
}

static const wchar_t** L_Timezones(wchar_t)
{
    return const_cast<const wchar_t**>(s_wtimezones);
}

// time_get

template <class C, class I> locale::id time_get<C, I>::id;

// 003431b8
template <class C, class I> time_base::dateorder time_get<C, I>::do_date_order() const
{
    return time_base::no_order;
}

// %-format directives read in turn; anything else must match literally.
template <class C, class I>
I time_get<C, I>::_M_extract_via_format(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm,
    const C* format) const
{
    const locale& loc = io._M_getloc();
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);
    const ctype<C>& ct = use_facet<ctype<C>>(loc);
    const size_t len = char_traits<C>::length(format);

    ios_base::iostate tmperr = ios_base::goodbit;
    size_t i = 0;
    for (; beg != end && i < len && !tmperr; ++i) {
        if (ct.narrow(format[i], 0) == '%') {
            char c = ct.narrow(format[++i], 0);
            int mem = 0;
            if (c == 'E' || c == 'O')
                c = ct.narrow(format[++i], 0);
            const char* cs;
            C wcs[10];
            switch (c) {
            case 'a': {
                // abbreviated weekday name [tm_wday]
                const char_type* days1[7];
                L_DaysAbbreviated(tp, days1);
                beg = _M_extract_name(beg, end, tm->tm_wday, days1, 7, io, tmperr);
                break;
            }
            case 'A': {
                // weekday name [tm_wday]
                const char_type* days2[7];
                L_Days(tp, days2);
                beg = _M_extract_name(beg, end, tm->tm_wday, days2, 7, io, tmperr);
                break;
            }
            case 'h':
            case 'b': {
                // abbreviated month name [tm_mon]
                const char_type* months1[12];
                L_MonthsAbbreviated(tp, months1);
                beg = _M_extract_name(beg, end, tm->tm_mon, months1, 12, io, tmperr);
                break;
            }
            case 'B': {
                // month name [tm_mon]
                const char_type* months2[12];
                L_Months(tp, months2);
                beg = _M_extract_name(beg, end, tm->tm_mon, months2, 12, io, tmperr);
                break;
            }
            case 'c':
                // the default date and time
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, tp._M_data->_M_date_time_format);
                break;
            case 'd':
                // day [01, 31] [tm_mday]
                beg = _M_extract_num(beg, end, tm->tm_mday, 1, 31, 2, io, tmperr);
                break;
            case 'e':
                // day [1, 31], a single digit after a space [tm_mday]
                if (ct.is(ctype_base::space, *beg))
                    beg = _M_extract_num(++beg, end, tm->tm_mday, 1, 9, 1, io, tmperr);
                else
                    beg = _M_extract_num(beg, end, tm->tm_mday, 10, 31, 2, io, tmperr);
                break;
            case 'D':
                // %m/%d/%y [tm_mon, tm_mday, tm_year]
                cs = "%m/%d/%y";
                ct.widen(cs, cs + 9, wcs);
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, wcs);
                break;
            case 'H':
                // hour [00, 23] [tm_hour]
                beg = _M_extract_num(beg, end, tm->tm_hour, 0, 23, 2, io, tmperr);
                break;
            case 'I':
                // hour [01, 12] [tm_hour]
                beg = _M_extract_num(beg, end, tm->tm_hour, 1, 12, 2, io, tmperr);
                break;
            case 'm':
                // month [01, 12] [tm_mon]
                beg = _M_extract_num(beg, end, mem, 1, 12, 2, io, tmperr);
                if (!tmperr)
                    tm->tm_mon = mem - 1;
                break;
            case 'M':
                // minute [00, 59] [tm_min]
                beg = _M_extract_num(beg, end, tm->tm_min, 0, 59, 2, io, tmperr);
                break;
            case 'n':
                if (ct.narrow(*beg, 0) == '\n')
                    ++beg;
                else
                    tmperr |= ios_base::failbit;
                break;
            case 'R':
                // %H:%M
                cs = "%H:%M";
                ct.widen(cs, cs + 6, wcs);
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, wcs);
                break;
            case 'S':
                // seconds [00, 61] (C89) [tm_sec]
                beg = _M_extract_num(beg, end, tm->tm_sec, 0, 61, 2, io, tmperr);
                break;
            case 't':
                if (ct.narrow(*beg, 0) == '\t')
                    ++beg;
                else
                    tmperr |= ios_base::failbit;
                break;
            case 'T':
                // %H:%M:%S
                cs = "%H:%M:%S";
                ct.widen(cs, cs + 9, wcs);
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, wcs);
                break;
            case 'x':
                // the locale's date
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, tp._M_data->_M_date_format);
                break;
            case 'X':
                // the locale's time
                beg = _M_extract_via_format(beg, end, io, tmperr, tm, tp._M_data->_M_time_format);
                break;
            case 'y':
            case 'C':
            case 'Y':
                // two digits are years since 1900, four the full year (libstdc++/26701)
                beg = _M_extract_num(beg, end, mem, 0, 9999, 4, io, tmperr);
                if (!tmperr)
                    tm->tm_year = mem < 0 ? mem + 100 : mem - 1900;
                break;
            case 'Z':
                // time zone
                if (ct.is(ctype_base::upper, *beg)) {
                    int tmp;
                    beg = _M_extract_name(beg, end, tmp, L_Timezones(C()), 14, io, tmperr);

                    // GMT may carry an offset
                    if (beg != end && !tmperr && tmp == 0 && (*beg == ct.widen('-') || *beg == ct.widen('+'))) {
                        beg = _M_extract_num(beg, end, tmp, 0, 23, 2, io, tmperr);
                        beg = _M_extract_num(beg, end, tmp, 0, 59, 2, io, tmperr);
                    }
                } else
                    tmperr |= ios_base::failbit;
                break;
            default:
                tmperr |= ios_base::failbit;
            }
        } else {
            // a literal character must match
            if (format[i] == *beg)
                ++beg;
            else
                tmperr |= ios_base::failbit;
        }
    }

    if (tmperr || i != len)
        err |= ios_base::failbit;

    return beg;
}

// up to len digits in [min, max]; a 4 digit field read as 2 digits gives value - 100 (for the year).
template <class C, class I>
I time_get<C, I>::_M_extract_num(iter_type beg, iter_type end, int& member, int min, int max, size_t len,
    ios_base& io, ios_base::iostate& err) const
{
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    // works for the lengths used: 1, 2 and 4
    int mult = len == 2 ? 10 : (len == 4 ? 1000 : 1);

    ++min;
    size_t i = 0;
    int value = 0;
    for (; beg != end && i < len; ++beg, ++i) {
        const char c = ct.narrow(*beg, '*');
        if (c >= '0' && c <= '9') {
            value = value * 10 + (c - '0');
            const int valuec = value * mult;
            if (valuec > max || valuec + mult < min)
                break;
            mult /= 10;
        } else
            break;
    }
    if (i == len)
        member = value;
    else if (len == 4 && i == 2)
        member = value - 100;
    else
        err |= ios_base::failbit;

    return beg;
}

// the one name the input spells out completely (a capital first letter matches too).
template <class C, class I>
I time_get<C, I>::_M_extract_name(iter_type beg, iter_type end, int& member, const C** names, size_t indexlen,
    ios_base& io, ios_base::iostate& err) const
{
    typedef char_traits<C> traits_type;
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    int* matches = static_cast<int*>(alloca(sizeof(int) * indexlen));
    size_t nmatches = 0;
    size_t pos = 0;
    bool testvalid = true;
    const char_type* name;

    // first character matches, lower or upper case
    if (beg != end) {
        const char_type c = *beg;
        for (size_t i1 = 0; i1 < indexlen; ++i1)
            if (c == names[i1][0] || c == ct.toupper(names[i1][0]))
                matches[nmatches++] = i1;
    }

    while (nmatches > 1) {
        // the shortest candidate
        size_t minlen = traits_type::length(names[matches[0]]);
        for (size_t i2 = 1; i2 < nmatches; ++i2)
            minlen = minlen < traits_type::length(names[matches[i2]]) ? minlen :
                                                                         traits_type::length(names[matches[i2]]);
        ++beg, ++pos;
        if (pos < minlen && beg != end)
            for (size_t i3 = 0; i3 < nmatches;) {
                name = names[matches[i3]];
                if (!(name[pos] == *beg))
                    matches[i3] = matches[--nmatches];
                else
                    ++i3;
            }
        else
            break;
    }

    if (nmatches == 1) {
        // the rest of the name
        ++beg, ++pos;
        name = names[matches[0]];
        const size_t len = traits_type::length(name);
        while (pos < len && beg != end && name[pos] == *beg)
            ++beg, ++pos;

        if (len == pos)
            member = matches[0];
        else
            testvalid = false;
    } else
        testvalid = false;
    if (!testvalid)
        err |= ios_base::failbit;

    return beg;
}

// names holds the abbreviated names then the full ones; either form is accepted.
template <class C, class I>
I time_get<C, I>::_M_extract_wday_or_month(iter_type beg, iter_type end, int& member, const C** names,
    size_t indexlen, ios_base& io, ios_base::iostate& err) const
{
    typedef char_traits<C> traits_type;
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);

    int* matches = static_cast<int*>(alloca(2 * sizeof(int) * indexlen));
    size_t nmatches = 0;
    size_t* matches_lengths = 0;
    size_t pos = 0;

    if (beg != end) {
        const char_type c = *beg;
        for (size_t i = 0; i < 2 * indexlen; ++i)
            if (c == names[i][0] || c == ct.toupper(names[i][0]))
                matches[nmatches++] = i;
    }

    if (nmatches) {
        ++beg, ++pos;

        matches_lengths = static_cast<size_t*>(alloca(sizeof(size_t) * nmatches));
        for (size_t i = 0; i < nmatches; ++i)
            matches_lengths[i] = traits_type::length(names[matches[i]]);
    }

    for (; beg != end; ++beg, ++pos) {
        size_t nskipped = 0;
        const char_type c = *beg;
        for (size_t i = 0; i < nmatches;) {
            const char_type* name = names[matches[i]];
            if (pos >= matches_lengths[i])
                ++nskipped, ++i;
            else if (!(name[pos] == c)) {
                --nmatches;
                matches[i] = matches[nmatches];
                matches_lengths[i] = matches_lengths[nmatches];
            } else
                ++i;
        }
        if (nskipped == nmatches)
            break;
    }

    if ((nmatches == 1 && matches_lengths[0] == pos) ||
        (nmatches == 2 && (matches_lengths[0] == pos || matches_lengths[1] == pos)))
        member = (static_cast<size_t>(matches[0]) >= indexlen ? matches[0] - indexlen : matches[0]);
    else
        err |= ios_base::failbit;

    return beg;
}

template <class C, class I>
I time_get<C, I>::do_get_time(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
{
    const locale& loc = io._M_getloc();
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);
    beg = _M_extract_via_format(beg, end, io, err, tm, tp._M_data->_M_time_format);
    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I time_get<C, I>::do_get_date(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
{
    const locale& loc = io._M_getloc();
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);
    beg = _M_extract_via_format(beg, end, io, err, tm, tp._M_data->_M_date_format);
    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I time_get<C, I>::do_get_weekday(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
{
    const locale& loc = io._M_getloc();
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);
    const char_type* days[14];
    L_DaysAbbreviated(tp, days);
    L_Days(tp, days + 7);
    int tmpwday;
    ios_base::iostate tmperr = ios_base::goodbit;

    beg = _M_extract_wday_or_month(beg, end, tmpwday, days, 7, io, tmperr);
    if (!tmperr)
        tm->tm_wday = tmpwday;
    else
        err |= ios_base::failbit;

    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I time_get<C, I>::do_get_monthname(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err,
    tm* tm) const
{
    const locale& loc = io._M_getloc();
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);
    const char_type* months[24];
    L_MonthsAbbreviated(tp, months);
    L_Months(tp, months + 12);
    int tmpmon;
    ios_base::iostate tmperr = ios_base::goodbit;

    beg = _M_extract_wday_or_month(beg, end, tmpmon, months, 12, io, tmperr);
    if (!tmperr)
        tm->tm_mon = tmpmon;
    else
        err |= ios_base::failbit;

    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

template <class C, class I>
I time_get<C, I>::do_get_year(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
{
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);
    (void)ct;
    int tmpyear;
    ios_base::iostate tmperr = ios_base::goodbit;

    beg = _M_extract_num(beg, end, tmpyear, 0, 9999, 4, io, tmperr);
    if (!tmperr)
        tm->tm_year = tmpyear < 0 ? tmpyear + 100 : tmpyear - 1900;
    else
        err |= ios_base::failbit;

    if (beg == end)
        err |= ios_base::eofbit;
    return beg;
}

// time_put

template <class C, class O> locale::id time_put<C, O>::id;

// a format string: each %x (with an E or O modifier) goes through do_put, the rest is copied.
template <class C, class O>
O time_put<C, O>::put(iter_type s, ios_base& io, char_type fill, const tm* tm, const C* beg, const C* end) const
{
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);
    for (; beg != end; ++beg)
        if (ct.narrow(*beg, 0) != '%') {
            *s = *beg;
            ++s;
        } else if (++beg != end) {
            char format;
            char mod = 0;
            const char c = ct.narrow(*beg, 0);
            if (c != 'E' && c != 'O')
                format = c;
            else if (++beg != end) {
                mod = c;
                format = ct.narrow(*beg, 0);
            } else
                break;
            s = this->do_put(s, io, fill, tm, format, mod);
        } else
            break;
    return s;
}

// 00347484: strftime through __timepunct into a 128 character buffer.
template <class C, class O>
O time_put<C, O>::do_put(iter_type s, ios_base& io, char_type, const tm* tm, char format, char mod) const
{
    const locale& loc = io._M_getloc();
    const ctype<C>& ct = use_facet<ctype<C>>(loc);
    const __timepunct<C>& tp = use_facet<__timepunct<C>>(loc);

    const size_t maxlen = 128;
    char_type res[maxlen];

    // %, then the modifier if any, then the format character
    char_type fmt[4];
    fmt[0] = ct.widen('%');
    if (!mod) {
        fmt[1] = format;
        fmt[2] = char_type();
    } else {
        fmt[1] = mod;
        fmt[2] = format;
        fmt[3] = char_type();
    }

    tp._M_put(res, maxlen, fmt, tm);

    return __write(s, res, char_traits<char_type>::length(res));
}

// locale-inst.cc / wlocale-inst.cc

template struct __use_cache<__numpunct_cache<char>>;
template struct __use_cache<__numpunct_cache<wchar_t>>;
template struct __numpunct_cache<char>;
template struct __numpunct_cache<wchar_t>;
template class num_get<char>;
template class num_get<wchar_t>;
template class num_put<char>;
template class num_put<wchar_t>;
template struct __use_cache<__moneypunct_cache<char, true>>;
template struct __use_cache<__moneypunct_cache<char, false>>;
template struct __use_cache<__moneypunct_cache<wchar_t, true>>;
template struct __use_cache<__moneypunct_cache<wchar_t, false>>;
template struct __moneypunct_cache<char, true>;
template struct __moneypunct_cache<char, false>;
template struct __moneypunct_cache<wchar_t, true>;
template struct __moneypunct_cache<wchar_t, false>;
template class money_get<char>;
template class money_get<wchar_t>;
template class money_put<char>;
template class money_put<wchar_t>;
template class time_get<char>;
template class time_get<wchar_t>;
template class time_get_byname<char>;
template class time_get_byname<wchar_t>;
template class time_put<char>;
template class time_put<wchar_t>;
template class time_put_byname<char>;
template class time_put_byname<wchar_t>;
template struct __pad<char>;
template struct __pad<wchar_t>;
template char* __add_grouping(char*, char, const char*, size_t, const char*, const char*);
template wchar_t* __add_grouping(wchar_t*, wchar_t, const char*, size_t, const wchar_t*, const wchar_t*);
template const num_get<char>& use_facet<num_get<char>>(const locale&);
template const num_get<wchar_t>& use_facet<num_get<wchar_t>>(const locale&);
template const num_put<char>& use_facet<num_put<char>>(const locale&);
template const num_put<wchar_t>& use_facet<num_put<wchar_t>>(const locale&);
template bool has_facet<num_get<char>>(const locale&);
template bool has_facet<num_get<wchar_t>>(const locale&);
template bool has_facet<num_put<char>>(const locale&);
template bool has_facet<num_put<wchar_t>>(const locale&);
template const ctype<char>& use_facet<ctype<char>>(const locale&);
template const ctype<wchar_t>& use_facet<ctype<wchar_t>>(const locale&);
template const money_get<char>& use_facet<money_get<char>>(const locale&);
template bool has_facet<money_get<char>>(const locale&);
template const money_get<wchar_t>& use_facet<money_get<wchar_t>>(const locale&);
template bool has_facet<money_get<wchar_t>>(const locale&);
template const money_put<char>& use_facet<money_put<char>>(const locale&);
template bool has_facet<money_put<char>>(const locale&);
template const money_put<wchar_t>& use_facet<money_put<wchar_t>>(const locale&);
template bool has_facet<money_put<wchar_t>>(const locale&);
template const time_get<char>& use_facet<time_get<char>>(const locale&);
template bool has_facet<time_get<char>>(const locale&);
template const time_get<wchar_t>& use_facet<time_get<wchar_t>>(const locale&);
template bool has_facet<time_get<wchar_t>>(const locale&);
template const time_put<char>& use_facet<time_put<char>>(const locale&);
template bool has_facet<time_put<char>>(const locale&);
template const time_put<wchar_t>& use_facet<time_put<wchar_t>>(const locale&);
template bool has_facet<time_put<wchar_t>>(const locale&);
template bool has_facet<ctype<char>>(const locale&);
template bool has_facet<ctype<wchar_t>>(const locale&);
template const codecvt<char, char, mbstate_t>& use_facet<codecvt<char, char, mbstate_t>>(const locale&);
template const codecvt<wchar_t, char, mbstate_t>& use_facet<codecvt<wchar_t, char, mbstate_t>>(const locale&);
template bool has_facet<codecvt<char, char, mbstate_t>>(const locale&);
template bool has_facet<codecvt<wchar_t, char, mbstate_t>>(const locale&);

} // namespace zamf_rt
