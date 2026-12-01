// gnustl (gcc 4.6) <bits/locale_facets.h> ctype and <bits/codecvt.h>, with bionic's ctype_base.
#pragma once

#include "rt_locale.h"

#include <string.h>
#include <wchar.h>
#include <wctype.h>

namespace zamf_rt {

// config/os/bionic/ctype_base.h: bionic's _ctype_ bits.
struct ctype_base {
    typedef const int* __to_type;
    typedef char mask;
    static const mask upper = 0x01;
    static const mask lower = 0x02;
    static const mask alpha = upper | lower;
    static const mask digit = 0x04;
    static const mask xdigit = 0x40 | digit;
    static const mask space = 0x08;
    static const mask print = static_cast<char>(0x10 | upper | lower | digit | 0x80);
    static const mask graph = 0x10 | upper | lower | digit;
    static const mask cntrl = 0x20;
    static const mask punct = 0x10;
    static const mask alnum = upper | lower | digit;
};

template <class C> class __ctype_abstract_base : public locale::facet, public ctype_base {
public:
    typedef C char_type;

    bool is(mask m, char_type c) const { return this->do_is(m, c); }
    const char_type* is(const char_type* lo, const char_type* hi, mask* vec) const { return this->do_is(lo, hi, vec); }
    const char_type* scan_is(mask m, const char_type* lo, const char_type* hi) const
    {
        return this->do_scan_is(m, lo, hi);
    }
    const char_type* scan_not(mask m, const char_type* lo, const char_type* hi) const
    {
        return this->do_scan_not(m, lo, hi);
    }
    char_type toupper(char_type c) const { return this->do_toupper(c); }
    char_type tolower(char_type c) const { return this->do_tolower(c); }
    char_type widen(char c) const { return this->do_widen(c); }
    const char* widen(const char* lo, const char* hi, char_type* to) const { return this->do_widen(lo, hi, to); }
    char narrow(char_type c, char dfault) const { return this->do_narrow(c, dfault); }
    const char_type* narrow(const char_type* lo, const char_type* hi, char dfault, char* to) const
    {
        return this->do_narrow(lo, hi, dfault, to);
    }

protected:
    explicit __ctype_abstract_base(size_t refs = 0) : facet(refs) {}
    // 003431f0-like dtors: 00343218 (char complete), 00343af4 (char deleting), 0035aa34 / 0035b350 (wchar_t)
    virtual ~__ctype_abstract_base() {}

    virtual bool do_is(mask m, char_type c) const = 0;
    virtual const char_type* do_is(const char_type* lo, const char_type* hi, mask* vec) const = 0;
    virtual const char_type* do_scan_is(mask m, const char_type* lo, const char_type* hi) const = 0;
    virtual const char_type* do_scan_not(mask m, const char_type* lo, const char_type* hi) const = 0;
    virtual char_type do_toupper(char_type c) const = 0;
    virtual const char_type* do_toupper(char_type* lo, const char_type* hi) const = 0;
    virtual char_type do_tolower(char_type c) const = 0;
    virtual const char_type* do_tolower(char_type* lo, const char_type* hi) const = 0;
    virtual char_type do_widen(char c) const = 0;
    virtual const char* do_widen(const char* lo, const char* hi, char_type* to) const = 0;
    virtual char do_narrow(char_type c, char dfault) const = 0;
    virtual const char_type* do_narrow(const char_type* lo, const char_type* hi, char dfault, char* to) const = 0;
};

template <class C> class ctype;

// the char specialization classifies through its table (bionic's _ctype_ + 1 by default). ARM size 0x220.
template <> class ctype<char> : public locale::facet, public ctype_base {
public:
    typedef char char_type;

    static locale::id id;
    static const size_t table_size = 1 + static_cast<unsigned char>(-1);

    explicit ctype(const mask* table = 0, bool del = false, size_t refs = 0);

    bool is(mask m, char c) const { return _M_table[static_cast<unsigned char>(c)] & m; }
    const char* is(const char* lo, const char* hi, mask* vec) const
    {
        while (lo < hi)
            *vec++ = _M_table[static_cast<unsigned char>(*lo++)];
        return hi;
    }
    const char* scan_is(mask m, const char* lo, const char* hi) const
    {
        while (lo < hi && !(_M_table[static_cast<unsigned char>(*lo)] & m))
            ++lo;
        return lo;
    }
    const char* scan_not(mask m, const char* lo, const char* hi) const
    {
        while (lo < hi && (_M_table[static_cast<unsigned char>(*lo)] & m) != 0)
            ++lo;
        return lo;
    }
    char_type toupper(char_type c) const { return this->do_toupper(c); }
    char_type tolower(char_type c) const { return this->do_tolower(c); }

    char_type widen(char c) const
    {
        if (_M_widen_ok)
            return _M_widen[static_cast<unsigned char>(c)];
        this->_M_widen_init();
        return this->do_widen(c);
    }

    const char* widen(const char* lo, const char* hi, char_type* to) const
    {
        if (_M_widen_ok == 1) {
            memcpy(to, lo, hi - lo);
            return hi;
        }
        if (!_M_widen_ok)
            _M_widen_init();
        return this->do_widen(lo, hi, to);
    }

    char narrow(char_type c, char dfault) const
    {
        if (_M_narrow[static_cast<unsigned char>(c)])
            return _M_narrow[static_cast<unsigned char>(c)];
        const char t = do_narrow(c, dfault);
        if (t != dfault)
            _M_narrow[static_cast<unsigned char>(c)] = t;
        return t;
    }

    const mask* table() const throw() { return _M_table; }
    static const mask* classic_table() throw();

    void _M_narrow_init() const;
    void _M_widen_init() const;

protected:
    virtual ~ctype();
    virtual char_type do_toupper(char_type c) const;
    virtual const char_type* do_toupper(char_type* lo, const char_type* hi) const;
    virtual char_type do_tolower(char_type c) const;
    virtual const char_type* do_tolower(char_type* lo, const char_type* hi) const;
    virtual char_type do_widen(char c) const;
    virtual const char* do_widen(const char* lo, const char* hi, char_type* to) const;
    virtual char do_narrow(char_type c, char dfault) const;
    virtual const char_type* do_narrow(const char_type* lo, const char_type* hi, char dfault, char* to) const;

    __c_locale _M_c_locale_ctype;  // 0x08: not set by the constructor (bionic)
    bool _M_del;                   // 0x0c
    __to_type _M_toupper;          // 0x10
    __to_type _M_tolower;          // 0x14
    const mask* _M_table;          // 0x18
    mutable char _M_widen_ok;      // 0x1c
    mutable char _M_widen[1 + static_cast<unsigned char>(-1)];  // 0x1d
    mutable char _M_narrow[1 + static_cast<unsigned char>(-1)]; // 0x11d
    mutable char _M_narrow_ok;     // 0x21d
};

// the wchar_t specialization classifies through the c library's wide functions. ARM size 0x4e0.
template <> class ctype<wchar_t> : public __ctype_abstract_base<wchar_t> {
public:
    typedef wchar_t char_type;
    typedef wctype_t __wmask_type;

    static locale::id id;

    explicit ctype(size_t refs = 0);

protected:
    __wmask_type _M_convert_to_wmask(const mask m) const throw();

    virtual ~ctype();
    virtual bool do_is(mask m, char_type c) const;
    virtual const char_type* do_is(const char_type* lo, const char_type* hi, mask* vec) const;
    virtual const char_type* do_scan_is(mask m, const char_type* lo, const char_type* hi) const;
    virtual const char_type* do_scan_not(mask m, const char_type* lo, const char_type* hi) const;
    virtual char_type do_toupper(char_type c) const;
    virtual const char_type* do_toupper(char_type* lo, const char_type* hi) const;
    virtual char_type do_tolower(char_type c) const;
    virtual const char_type* do_tolower(char_type* lo, const char_type* hi) const;
    virtual char_type do_widen(char c) const;
    virtual const char* do_widen(const char* lo, const char* hi, char_type* to) const;
    virtual char do_narrow(char_type c, char dfault) const;
    virtual const char_type* do_narrow(const char_type* lo, const char_type* hi, char dfault, char* to) const;

    void _M_initialize_ctype() throw();

    __c_locale _M_c_locale_ctype;   // 0x08
    bool _M_narrow_ok;              // 0x0c
    char _M_narrow[128];            // 0x0d
    wint_t _M_widen[1 + static_cast<unsigned char>(-1)]; // 0x90
    mask _M_bit[16];                // 0x490
    __wmask_type _M_wmask[16];      // 0x4a0
};

template <class C> class ctype_byname;

template <> class ctype_byname<char> : public ctype<char> {
public:
    explicit ctype_byname(const char* s, size_t refs = 0);

protected:
    virtual ~ctype_byname();
};

template <> class ctype_byname<wchar_t> : public ctype<wchar_t> {
public:
    explicit ctype_byname(const char* s, size_t refs = 0);

protected:
    virtual ~ctype_byname();
};

// <bits/codecvt.h>

class codecvt_base {
public:
    enum result { ok, partial, error, noconv };
};

template <class I, class E, class S> class __codecvt_abstract_base : public locale::facet, public codecvt_base {
public:
    typedef codecvt_base::result result;
    typedef I intern_type;
    typedef E extern_type;
    typedef S state_type;

    result out(state_type& state, const intern_type* from, const intern_type* from_end,
        const intern_type*& from_next, extern_type* to, extern_type* to_end, extern_type*& to_next) const
    {
        return this->do_out(state, from, from_end, from_next, to, to_end, to_next);
    }
    result unshift(state_type& state, extern_type* to, extern_type* to_end, extern_type*& to_next) const
    {
        return this->do_unshift(state, to, to_end, to_next);
    }
    result in(state_type& state, const extern_type* from, const extern_type* from_end,
        const extern_type*& from_next, intern_type* to, intern_type* to_end, intern_type*& to_next) const
    {
        return this->do_in(state, from, from_end, from_next, to, to_end, to_next);
    }
    int encoding() const throw() { return this->do_encoding(); }
    bool always_noconv() const throw() { return this->do_always_noconv(); }
    int length(state_type& state, const extern_type* from, const extern_type* end, size_t max) const
    {
        return this->do_length(state, from, end, max);
    }
    int max_length() const throw() { return this->do_max_length(); }

protected:
    explicit __codecvt_abstract_base(size_t refs = 0) : locale::facet(refs) {}
    // 003431f0 (char complete), 00343b24 (char deleting), 0035aa5c / 0035b320 (wchar_t)
    virtual ~__codecvt_abstract_base() {}

    virtual result do_out(state_type& state, const intern_type* from, const intern_type* from_end,
        const intern_type*& from_next, extern_type* to, extern_type* to_end, extern_type*& to_next) const = 0;
    virtual result do_unshift(state_type& state, extern_type* to, extern_type* to_end, extern_type*& to_next) const = 0;
    virtual result do_in(state_type& state, const extern_type* from, const extern_type* from_end,
        const extern_type*& from_next, intern_type* to, intern_type* to_end, intern_type*& to_next) const = 0;
    virtual int do_encoding() const throw() = 0;
    virtual bool do_always_noconv() const throw() = 0;
    virtual int do_length(state_type&, const extern_type* from, const extern_type* end, size_t max) const = 0;
    virtual int do_max_length() const throw() = 0;
};

template <class I, class E, class S> class codecvt;

#define ZAMF_RT_CODECVT_SPEC(I)                                                                                      \
    template <> class codecvt<I, char, mbstate_t> : public __codecvt_abstract_base<I, char, mbstate_t> {           \
    public:                                                                                                         \
        typedef I intern_type;                                                                                      \
        typedef char extern_type;                                                                                   \
        typedef mbstate_t state_type;                                                                               \
        static locale::id id;                                                                                       \
        explicit codecvt(size_t refs = 0);                                                                          \
        explicit codecvt(__c_locale cloc, size_t refs);                                                             \
                                                                                                                    \
    protected:                                                                                                      \
        virtual ~codecvt();                                                                                         \
        virtual result do_out(state_type& state, const intern_type* from, const intern_type* from_end,              \
            const intern_type*& from_next, extern_type* to, extern_type* to_end, extern_type*& to_next) const;      \
        virtual result do_unshift(state_type& state, extern_type* to, extern_type* to_end, extern_type*& to_next) const; \
        virtual result do_in(state_type& state, const extern_type* from, const extern_type* from_end,               \
            const extern_type*& from_next, intern_type* to, intern_type* to_end, intern_type*& to_next) const;      \
        virtual int do_encoding() const throw();                                                                    \
        virtual bool do_always_noconv() const throw();                                                              \
        virtual int do_length(state_type&, const extern_type* from, const extern_type* end, size_t max) const;      \
        virtual int do_max_length() const throw();                                                                  \
                                                                                                                    \
        __c_locale _M_c_locale_codecvt; /* 0x08 */                                                                  \
    };

ZAMF_RT_CODECVT_SPEC(char)
ZAMF_RT_CODECVT_SPEC(wchar_t)
#undef ZAMF_RT_CODECVT_SPEC

template <class I, class E, class S> class codecvt_byname : public codecvt<I, E, S> {
public:
    explicit codecvt_byname(const char* s, size_t refs = 0) : codecvt<I, E, S>(refs)
    {
        if (strcmp(s, "C") != 0 && strcmp(s, "POSIX") != 0) {
            this->_S_destroy_c_locale(this->_M_c_locale_codecvt);
            this->_S_create_c_locale(this->_M_c_locale_codecvt, s);
        }
    }

protected:
    // 003435dc / 00343ac4 (char), 0035ae20 / 0035b2c0 (wchar_t)
    virtual ~codecvt_byname() {}
};

} // namespace zamf_rt
