// gnustl (gcc 4.6) ctype.cc, codecvt.cc, config/os/bionic/ctype_noninline.h and the generic
// ctype_members.cc / codecvt_members.cc.
#include "rt_ctype.h"

#include <stdlib.h>
#include <string.h>

// bionic's ctype table, as libc exports it.
extern "C" const char* _ctype_;

namespace zamf_rt {

// bionic's MB_CUR_MAX is the constant 1, folded into the code.
static const int kMbCurMax = 1;
static const int kMbLenMax = 4;

locale::id ctype<char>::id;
locale::id ctype<wchar_t>::id;
locale::id codecvt<char, char, mbstate_t>::id;
locale::id codecvt<wchar_t, char, mbstate_t>::id;

// ctype<char>

// 0036fdb0
const ctype_base::mask* ctype<char>::classic_table() throw()
{
    return _ctype_ + 1;
}

// 0036fe84: the c locale is not set here (bionic).
ctype<char>::ctype(const mask* table, bool del, size_t refs) :
    facet(refs), _M_del(table != 0 && del), _M_toupper(nullptr), _M_tolower(nullptr),
    _M_table(table ? table : classic_table())
{
    memset(_M_widen, 0, sizeof(_M_widen));
    _M_widen_ok = 0;
    memset(_M_narrow, 0, sizeof(_M_narrow));
    _M_narrow_ok = 0;
}

// 0036fd04 (complete, landing pad 0036fd4c), 0036fd5c (deleting)
ctype<char>::~ctype()
{
    _S_destroy_c_locale(_M_c_locale_ctype);
    if (_M_del)
        delete[] this->table();
}

// 0036fb88
char ctype<char>::do_toupper(char c) const
{
    int x = c;
    return (this->is(ctype_base::lower, c) ? (x - 'a' + 'A') : x);
}

// 0036fba4
const char* ctype<char>::do_toupper(char* low, const char* high) const
{
    while (low < high) {
        *low = this->do_toupper(*low);
        ++low;
    }
    return high;
}

// 0036fbe4
char ctype<char>::do_tolower(char c) const
{
    int x = c;
    return (this->is(ctype_base::upper, c) ? (x - 'A' + 'a') : x);
}

// 0036fc00
const char* ctype<char>::do_tolower(char* low, const char* high) const
{
    while (low < high) {
        *low = this->do_tolower(*low);
        ++low;
    }
    return high;
}

// 0036fb78
char ctype<char>::do_widen(char c) const
{
    return c;
}

// 0036fd94
const char* ctype<char>::do_widen(const char* lo, const char* hi, char* dest) const
{
    memcpy(dest, lo, hi - lo);
    return hi;
}

// 0036fb80
char ctype<char>::do_narrow(char c, char) const
{
    return c;
}

// 0036fd78
const char* ctype<char>::do_narrow(const char* lo, const char* hi, char, char* dest) const
{
    memcpy(dest, lo, hi - lo);
    return hi;
}

// 0036ff40: 1 when narrowing changes nothing (also for a zero), 2 otherwise.
void ctype<char>::_M_narrow_init() const
{
    char tmp[sizeof(_M_narrow)];
    for (size_t i = 0; i < sizeof(_M_narrow); ++i)
        tmp[i] = i;
    do_narrow(tmp, tmp + sizeof(tmp), 0, _M_narrow);

    _M_narrow_ok = 1;
    if (memcmp(tmp, _M_narrow, sizeof(_M_narrow)))
        _M_narrow_ok = 2;
    else {
        // zero again with another default
        char c;
        do_narrow(tmp, tmp + 1, 1, &c);
        if (c == 1)
            _M_narrow_ok = 2;
    }
}

// 0036fff0: 1 when widening changes nothing, 2 otherwise.
void ctype<char>::_M_widen_init() const
{
    char tmp[sizeof(_M_widen)];
    for (size_t i = 0; i < sizeof(_M_widen); ++i)
        tmp[i] = i;
    do_widen(tmp, tmp + sizeof(tmp), _M_widen);

    _M_widen_ok = 1;
    if (memcmp(tmp, _M_widen, sizeof(_M_widen)))
        _M_widen_ok = 2;
}

// 00372308 (landing pad 00372390)
ctype_byname<char>::ctype_byname(const char* s, size_t refs) : ctype<char>(0, false, refs)
{
    if (strcmp(s, "C") != 0 && strcmp(s, "POSIX") != 0) {
        this->_S_destroy_c_locale(this->_M_c_locale_ctype);
        this->_S_create_c_locale(this->_M_c_locale_ctype, s);
    }
}

// 003722c4 (complete), 003722ec (deleting)
ctype_byname<char>::~ctype_byname()
{
}

// ctype<wchar_t>

// 0037005c (landing pad 003700a8)
ctype<wchar_t>::ctype(size_t refs) : __ctype_abstract_base<wchar_t>(refs), _M_c_locale_ctype(_S_get_c_locale()),
    _M_narrow_ok(false)
{
    _M_initialize_ctype();
}

// 0036fc40 (complete), 0036fce8 (deleting)
ctype<wchar_t>::~ctype()
{
    _S_destroy_c_locale(_M_c_locale_ctype);
}

// 003723a8
ctype<wchar_t>::__wmask_type ctype<wchar_t>::_M_convert_to_wmask(const mask m) const throw()
{
    __wmask_type ret;
    switch (m) {
    case space:
        ret = wctype("space");
        break;
    case print:
        ret = wctype("print");
        break;
    case cntrl:
        ret = wctype("cntrl");
        break;
    case upper:
        ret = wctype("upper");
        break;
    case lower:
        ret = wctype("lower");
        break;
    case alpha:
        ret = wctype("alpha");
        break;
    case digit:
        ret = wctype("digit");
        break;
    case punct:
        ret = wctype("punct");
        break;
    case xdigit:
        ret = wctype("xdigit");
        break;
    case alnum:
        ret = wctype("alnum");
        break;
    case graph:
        ret = wctype("graph");
        break;
    default:
        ret = __wmask_type();
    }
    return ret;
}

// 003724c4
wchar_t ctype<wchar_t>::do_toupper(wchar_t c) const
{
    return towupper(c);
}

// 003724cc
const wchar_t* ctype<wchar_t>::do_toupper(wchar_t* lo, const wchar_t* hi) const
{
    while (lo < hi) {
        *lo = towupper(*lo);
        ++lo;
    }
    return hi;
}

// 003724fc
wchar_t ctype<wchar_t>::do_tolower(wchar_t c) const
{
    return towlower(c);
}

// 00372504
const wchar_t* ctype<wchar_t>::do_tolower(wchar_t* lo, const wchar_t* hi) const
{
    while (lo < hi) {
        *lo = towlower(*lo);
        ++lo;
    }
    return hi;
}

// 00372534: 16 bits checked, the categories' numbering being unknown.
bool ctype<wchar_t>::do_is(mask m, wchar_t c) const
{
    bool ret = false;
    const size_t bitmasksize = 15;
    for (size_t bitcur = 0; bitcur <= bitmasksize; ++bitcur)
        if (m & _M_bit[bitcur] && iswctype(c, _M_wmask[bitcur])) {
            ret = true;
            break;
        }
    return ret;
}

// 00372590
const wchar_t* ctype<wchar_t>::do_is(const wchar_t* lo, const wchar_t* hi, mask* vec) const
{
    for (; lo < hi; ++vec, ++lo) {
        const size_t bitmasksize = 15;
        mask m = 0;
        for (size_t bitcur = 0; bitcur <= bitmasksize; ++bitcur)
            if (iswctype(*lo, _M_wmask[bitcur]))
                m |= _M_bit[bitcur];
        *vec = m;
    }
    return hi;
}

// 00372610
const wchar_t* ctype<wchar_t>::do_scan_is(mask m, const wchar_t* lo, const wchar_t* hi) const
{
    while (lo < hi && !this->do_is(m, *lo))
        ++lo;
    return lo;
}

// 0037266c
const wchar_t* ctype<wchar_t>::do_scan_not(mask m, const wchar_t* lo, const wchar_t* hi) const
{
    while (lo < hi && this->do_is(m, *lo) != 0)
        ++lo;
    return lo;
}

// 003726c8
wchar_t ctype<wchar_t>::do_widen(char c) const
{
    return _M_widen[static_cast<unsigned char>(c)];
}

// 003726d4
const char* ctype<wchar_t>::do_widen(const char* lo, const char* hi, wchar_t* dest) const
{
    while (lo < hi) {
        *dest = _M_widen[static_cast<unsigned char>(*lo)];
        ++lo;
        ++dest;
    }
    return hi;
}

// 003726fc
char ctype<wchar_t>::do_narrow(wchar_t wc, char dfault) const
{
    if (wc >= 0 && wc < 128 && _M_narrow_ok)
        return _M_narrow[wc];
    const int c = wctob(wc);
    return (c == EOF ? dfault : static_cast<char>(c));
}

// 00372740
const wchar_t* ctype<wchar_t>::do_narrow(const wchar_t* lo, const wchar_t* hi, char dfault, char* dest) const
{
    if (_M_narrow_ok)
        while (lo < hi) {
            if (*lo >= 0 && *lo < 128)
                *dest = _M_narrow[*lo];
            else {
                const int c = wctob(*lo);
                *dest = (c == EOF ? dfault : static_cast<char>(c));
            }
            ++lo;
            ++dest;
        }
    else
        while (lo < hi) {
            const int c = wctob(*lo);
            *dest = (c == EOF ? dfault : static_cast<char>(c));
            ++lo;
            ++dest;
        }
    return hi;
}

// 003727e4: the narrow and widen tables and the class masks. mask is a char on bionic, so bits 8..15 are zero.
void ctype<wchar_t>::_M_initialize_ctype() throw()
{
    wint_t i;
    for (i = 0; i < 128; ++i) {
        const int c = wctob(i);
        if (c == EOF)
            break;
        else
            _M_narrow[i] = static_cast<char>(c);
    }
    if (i == 128)
        _M_narrow_ok = true;
    else
        _M_narrow_ok = false;
    for (size_t j = 0; j < sizeof(_M_widen) / sizeof(wint_t); ++j)
        _M_widen[j] = btowc(j);

    for (size_t j = 0; j <= 15; ++j) {
        _M_bit[j] = static_cast<mask>(1 << j);
        _M_wmask[j] = _M_convert_to_wmask(_M_bit[j]);
    }
}

// 0037011c (landing pad 003701a4)
ctype_byname<wchar_t>::ctype_byname(const char* s, size_t refs) : ctype<wchar_t>(refs)
{
    if (strcmp(s, "C") != 0 && strcmp(s, "POSIX") != 0) {
        this->_S_destroy_c_locale(this->_M_c_locale_ctype);
        this->_S_create_c_locale(this->_M_c_locale_ctype, s);
        this->_M_initialize_ctype();
    }
}

// 0036fca4 (complete, landing pad 0036fc7c), 0036fccc (deleting)
ctype_byname<wchar_t>::~ctype_byname()
{
}

// codecvt<char, char, mbstate_t>

// 0036fa38 (landing pad 0036fa74)
codecvt<char, char, mbstate_t>::codecvt(size_t refs) :
    __codecvt_abstract_base<char, char, mbstate_t>(refs), _M_c_locale_codecvt(_S_get_c_locale())
{
}

codecvt<char, char, mbstate_t>::codecvt(__c_locale cloc, size_t refs) :
    __codecvt_abstract_base<char, char, mbstate_t>(refs), _M_c_locale_codecvt(_S_clone_c_locale(cloc))
{
}

// 0036f938 (complete, landing pad 0036f974), 0036f99c (deleting)
codecvt<char, char, mbstate_t>::~codecvt()
{
    _S_destroy_c_locale(_M_c_locale_codecvt);
}

// 0036f8a8: char to char needs no conversion.
codecvt_base::result codecvt<char, char, mbstate_t>::do_out(state_type&, const intern_type* from,
    const intern_type*, const intern_type*& from_next, extern_type* to, extern_type*, extern_type*& to_next) const
{
    from_next = from;
    to_next = to;
    return noconv;
}

// 0036f8c4
codecvt_base::result codecvt<char, char, mbstate_t>::do_unshift(state_type&, extern_type* to, extern_type*,
    extern_type*& to_next) const
{
    to_next = to;
    return noconv;
}

// 0036f8d4
codecvt_base::result codecvt<char, char, mbstate_t>::do_in(state_type&, const extern_type* from,
    const extern_type*, const extern_type*& from_next, intern_type* to, intern_type*, intern_type*& to_next) const
{
    from_next = from;
    to_next = to;
    return noconv;
}

// 0036f8f0
int codecvt<char, char, mbstate_t>::do_encoding() const throw()
{
    return 1;
}

// 0036f8f8
bool codecvt<char, char, mbstate_t>::do_always_noconv() const throw()
{
    return true;
}

// 0036f900
int codecvt<char, char, mbstate_t>::do_length(state_type&, const extern_type* from, const extern_type* end,
    size_t max) const
{
    size_t d = static_cast<size_t>(end - from);
    return static_cast<int>(max < d ? max : d);
}

// 0036f918
int codecvt<char, char, mbstate_t>::do_max_length() const throw()
{
    return 1;
}

// codecvt<wchar_t, char, mbstate_t>

// 0036fad8 (landing pad 0036fb14)
codecvt<wchar_t, char, mbstate_t>::codecvt(size_t refs) :
    __codecvt_abstract_base<wchar_t, char, mbstate_t>(refs), _M_c_locale_codecvt(_S_get_c_locale())
{
}

codecvt<wchar_t, char, mbstate_t>::codecvt(__c_locale cloc, size_t refs) :
    __codecvt_abstract_base<wchar_t, char, mbstate_t>(refs), _M_c_locale_codecvt(_S_clone_c_locale(cloc))
{
}

// 0036f9b8 (complete, landing pad 0036f9f4), 0036fa1c (deleting)
codecvt<wchar_t, char, mbstate_t>::~codecvt()
{
    _S_destroy_c_locale(_M_c_locale_codecvt);
}

// 00371fac: wcrtomb one character at a time (the input is not zero terminated); straight into the output when it
// surely fits, else through a small buffer.
codecvt_base::result codecvt<wchar_t, char, mbstate_t>::do_out(state_type& state, const intern_type* from,
    const intern_type* from_end, const intern_type*& from_next, extern_type* to, extern_type* to_end,
    extern_type*& to_next) const
{
    result ret = ok;
    state_type tmp_state(state);

    if (kMbCurMax * (from_end - from) - (to_end - to) <= 0)
        while (from < from_end) {
            const size_t conv = wcrtomb(to, *from, &tmp_state);
            if (conv == static_cast<size_t>(-1)) {
                ret = error;
                break;
            }
            state = tmp_state;
            to += conv;
            from++;
        }
    else {
        extern_type buf[kMbLenMax];
        while (from < from_end && to < to_end) {
            const size_t conv = wcrtomb(buf, *from, &tmp_state);
            if (conv == static_cast<size_t>(-1)) {
                ret = error;
                break;
            } else if (conv > static_cast<size_t>(to_end - to)) {
                ret = partial;
                break;
            }

            memcpy(to, buf, conv);
            state = tmp_state;
            to += conv;
            from++;
        }
    }

    if (ret == ok && from < from_end)
        ret = partial;

    from_next = from;
    to_next = to;
    return ret;
}

// 0036f920
codecvt_base::result codecvt<wchar_t, char, mbstate_t>::do_unshift(state_type&, extern_type* to, extern_type*,
    extern_type*& to_next) const
{
    to_next = to;
    return noconv;
}

// 003720ec: mbrtowc one character at a time; an incomplete character at the end is partial.
codecvt_base::result codecvt<wchar_t, char, mbstate_t>::do_in(state_type& state, const extern_type* from,
    const extern_type* from_end, const extern_type*& from_next, intern_type* to, intern_type* to_end,
    intern_type*& to_next) const
{
    result ret = ok;
    state_type tmp_state(state);

    while (from < from_end && to < to_end) {
        size_t conv = mbrtowc(to, from, from_end - from, &tmp_state);
        if (conv == static_cast<size_t>(-1)) {
            ret = error;
            break;
        } else if (conv == static_cast<size_t>(-2)) {
            ret = partial;
            break;
        } else if (conv == 0) {
            conv = 1;
            *to = L'\0';
        }

        state = tmp_state;
        to++;
        from += conv;
    }

    if (ret == ok && from < from_end)
        ret = partial;

    from_next = from;
    to_next = to;
    return ret;
}

// 003721a8: single byte (MB_CUR_MAX is 1).
int codecvt<wchar_t, char, mbstate_t>::do_encoding() const throw()
{
    int ret = 0;
    if (kMbCurMax == 1)
        ret = 1;
    return ret;
}

// 0036f930
bool codecvt<wchar_t, char, mbstate_t>::do_always_noconv() const throw()
{
    return false;
}

// 003721b8
int codecvt<wchar_t, char, mbstate_t>::do_length(state_type& state, const extern_type* from,
    const extern_type* end, size_t max) const
{
    int ret = 0;
    state_type tmp_state(state);

    while (from < end && max) {
        size_t conv = mbrtowc(0, from, end - from, &tmp_state);
        if (conv == static_cast<size_t>(-1))
            break;
        else if (conv == static_cast<size_t>(-2))
            break;
        else if (conv == 0)
            conv = 1;

        state = tmp_state;
        from += conv;
        ret += conv;
        --max;
    }
    return ret;
}

// 003721b0
int codecvt<wchar_t, char, mbstate_t>::do_max_length() const throw()
{
    return kMbCurMax;
}

// the abstract base and _byname destructors are inline in rt_ctype.h; these make the instances.
template class __ctype_abstract_base<wchar_t>;
template class __codecvt_abstract_base<char, char, mbstate_t>;
template class __codecvt_abstract_base<wchar_t, char, mbstate_t>;
template class codecvt_byname<char, char, mbstate_t>;
template class codecvt_byname<wchar_t, char, mbstate_t>;

} // namespace zamf_rt
