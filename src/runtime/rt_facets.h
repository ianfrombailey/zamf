// gnustl (gcc 4.6) standard facets: bits/locale_facets.h, bits/locale_facets_nonio.h and the generic
// config/locale members.
#pragma once

#include "rt_locale.h"
#include "rt_ios.h"

namespace zamf_rt {

class __num_base {
public:
    enum { _S_ominus, _S_oplus, _S_ox, _S_oX, _S_odigits, _S_odigits_end = _S_odigits + 16,
           _S_oudigits = _S_odigits_end, _S_oudigits_end = _S_oudigits + 16, _S_oe = _S_odigits + 14,
           _S_oE = _S_oudigits + 14, _S_oend = _S_oudigits_end };
    enum { _S_iminus, _S_iplus, _S_ix, _S_iX, _S_izero, _S_ie = _S_izero + 14, _S_iE = _S_izero + 20,
           _S_iend = 26 };
    // "-+xX0123456789abcdef0123456789ABCDEF", "-+xX0123456789abcdefABCDEF"
    static const char* _S_atoms_out;
    static const char* _S_atoms_in;

    static void _S_format_float(const ios_base& io, char* fptr, char mod) throw();
};

bool __verify_grouping(const char* grouping, size_t grouping_size, const string& grouping_tmp) throw();

template <class C> struct __numpunct_cache : public locale::facet {
    const char* _M_grouping;        // +0x08
    size_t _M_grouping_size;        // +0x0c
    bool _M_use_grouping;           // +0x10
    const C* _M_truename;           // +0x14
    size_t _M_truename_size;        // +0x18
    const C* _M_falsename;          // +0x1c
    size_t _M_falsename_size;       // +0x20
    C _M_decimal_point;             // +0x24
    C _M_thousands_sep;             // +0x25 (char), +0x28 (wchar_t)
    C _M_atoms_out[__num_base::_S_oend];
    C _M_atoms_in[__num_base::_S_iend];
    bool _M_allocated;              // +0x64 (char), +0x124 (wchar_t)

    __numpunct_cache(size_t refs = 0) :
        facet(refs), _M_grouping(0), _M_grouping_size(0), _M_use_grouping(false), _M_truename(0),
        _M_truename_size(0), _M_falsename(0), _M_falsename_size(0), _M_decimal_point(C()),
        _M_thousands_sep(C()), _M_allocated(false)
    {
    }
    ~__numpunct_cache();
    // locale_facets.tcc; written in facets_io.cpp (main)
    void _M_cache(const locale& loc);
};

template <class C> class numpunct : public locale::facet {
public:
    typedef __numpunct_cache<C> __cache_type;
    __cache_type* _M_data; // +0x08
    static locale::id id;

    explicit numpunct(size_t refs = 0) : facet(refs), _M_data(0) { _M_initialize_numpunct(); }
    explicit numpunct(__cache_type* cache, size_t refs = 0) : facet(refs), _M_data(cache)
    {
        _M_initialize_numpunct();
    }
    explicit numpunct(__c_locale cloc, size_t refs = 0) : facet(refs), _M_data(0)
    {
        _M_initialize_numpunct(cloc);
    }
    virtual ~numpunct();

    void _M_initialize_numpunct(__c_locale cloc = 0);

    typedef basic_string<C> string_type;
    // public wrappers: 00344a9c.. (char), 0035c1d8.. (wchar_t)
    C decimal_point() const { return this->do_decimal_point(); }
    C thousands_sep() const { return this->do_thousands_sep(); }
    string grouping() const { return this->do_grouping(); }
    string_type truename() const { return this->do_truename(); }
    string_type falsename() const { return this->do_falsename(); }
    virtual C do_decimal_point() const { return _M_data->_M_decimal_point; }
    virtual C do_thousands_sep() const { return _M_data->_M_thousands_sep; }
    virtual string do_grouping() const { return string(_M_data->_M_grouping); }
    virtual string_type do_truename() const { return string_type(_M_data->_M_truename); }
    virtual string_type do_falsename() const { return string_type(_M_data->_M_falsename); }
};

template <class C> class numpunct_byname : public numpunct<C> {
public:
    explicit numpunct_byname(const char* s, size_t refs = 0) : numpunct<C>(refs)
    {
        if (::strcmp(s, "C") != 0 && ::strcmp(s, "POSIX") != 0) {
            __c_locale tmp;
            this->_S_create_c_locale(tmp, s);
            this->_M_initialize_numpunct(tmp);
            this->_S_destroy_c_locale(tmp);
        }
    }
    virtual ~numpunct_byname() {}
};

template <class C> __numpunct_cache<C>::~__numpunct_cache()
{
    if (_M_allocated) {
        delete[] _M_grouping;
        delete[] _M_truename;
        delete[] _M_falsename;
    }
}

class money_base {
public:
    enum part { none, space, symbol, sign, value };
    struct pattern {
        char field[4];
    };
    static const pattern _S_default_pattern;
    enum { _S_minus, _S_zero, _S_end = 11 };
    // "-0123456789"
    static const char* _S_atoms;
};

template <class C, bool Intl> struct __moneypunct_cache : public locale::facet {
    const char* _M_grouping;         // +0x08
    size_t _M_grouping_size;         // +0x0c
    bool _M_use_grouping;            // +0x10
    C _M_decimal_point;              // +0x11 (char), +0x14 (wchar_t)
    C _M_thousands_sep;
    const C* _M_curr_symbol;
    size_t _M_curr_symbol_size;
    const C* _M_positive_sign;
    size_t _M_positive_sign_size;
    const C* _M_negative_sign;
    size_t _M_negative_sign_size;
    int _M_frac_digits;
    money_base::pattern _M_pos_format;
    money_base::pattern _M_neg_format;
    C _M_atoms[money_base::_S_end];
    bool _M_allocated;               // +0x43 (char), +0x6c (wchar_t)

    // w false 0035bc7c (the _M_atoms are left as they are)
    __moneypunct_cache(size_t refs = 0) :
        facet(refs), _M_grouping(0), _M_grouping_size(0), _M_use_grouping(false), _M_decimal_point(C()),
        _M_thousands_sep(C()), _M_curr_symbol(0), _M_curr_symbol_size(0), _M_positive_sign(0),
        _M_positive_sign_size(0), _M_negative_sign(0), _M_negative_sign_size(0), _M_frac_digits(0),
        _M_pos_format(money_base::pattern()), _M_neg_format(money_base::pattern()), _M_allocated(false)
    {
    }
    ~__moneypunct_cache();
    // locale_facets_nonio.tcc; written in facets_io.cpp (main)
    void _M_cache(const locale& loc);
};

template <class C, bool Intl> __moneypunct_cache<C, Intl>::~__moneypunct_cache()
{
    if (_M_allocated) {
        delete[] _M_grouping;
        delete[] _M_curr_symbol;
        delete[] _M_positive_sign;
        delete[] _M_negative_sign;
    }
}

template <class C, bool Intl = false> class moneypunct : public locale::facet, public money_base {
public:
    typedef __moneypunct_cache<C, Intl> __cache_type;
    __cache_type* _M_data;                // +0x08
    __c_locale _M_c_locale_moneypunct;    // +0x0c
    const char* _M_name_moneypunct;       // +0x10
    static locale::id id;

    // w true 0035ba7c
    explicit moneypunct(size_t refs = 0) : facet(refs), _M_data(0) { _M_initialize_moneypunct(); }
    explicit moneypunct(__cache_type* cache, size_t refs = 0) : facet(refs), _M_data(cache)
    {
        _M_initialize_moneypunct();
    }
    explicit moneypunct(__c_locale cloc, const char* s, size_t refs = 0) : facet(refs), _M_data(0)
    {
        _M_initialize_moneypunct(cloc, s);
    }
    virtual ~moneypunct();

    void _M_initialize_moneypunct(__c_locale cloc = 0, const char* name = 0);

    typedef basic_string<C> string_type;
    // public wrappers (out of line for wchar_t: true 0035b96c.., false 0035bb6c.., same order)
    C decimal_point() const { return this->do_decimal_point(); }
    C thousands_sep() const { return this->do_thousands_sep(); }
    string grouping() const { return this->do_grouping(); }
    string_type curr_symbol() const { return this->do_curr_symbol(); }
    string_type positive_sign() const { return this->do_positive_sign(); }
    string_type negative_sign() const { return this->do_negative_sign(); }
    int frac_digits() const { return this->do_frac_digits(); }
    pattern pos_format() const { return this->do_pos_format(); }
    pattern neg_format() const { return this->do_neg_format(); }
    // 00343108, 00343114, 00343120 (char, false); w 0035a94c (wchar_t, false)
    virtual C do_decimal_point() const { return _M_data->_M_decimal_point; }
    virtual C do_thousands_sep() const { return _M_data->_M_thousands_sep; }
    virtual string do_grouping() const { return string(_M_data->_M_grouping); }
    virtual string_type do_curr_symbol() const { return string_type(_M_data->_M_curr_symbol); }
    virtual string_type do_positive_sign() const { return string_type(_M_data->_M_positive_sign); }
    virtual string_type do_negative_sign() const { return string_type(_M_data->_M_negative_sign); }
    virtual int do_frac_digits() const { return _M_data->_M_frac_digits; }
    virtual pattern do_pos_format() const { return _M_data->_M_pos_format; }
    virtual pattern do_neg_format() const { return _M_data->_M_neg_format; }
};

template <class C, bool Intl> class moneypunct_byname : public moneypunct<C, Intl> {
public:
    explicit moneypunct_byname(const char* s, size_t refs = 0) : moneypunct<C, Intl>(refs)
    {
        if (::strcmp(s, "C") != 0 && ::strcmp(s, "POSIX") != 0) {
            __c_locale tmp;
            this->_S_create_c_locale(tmp, s);
            this->_M_initialize_moneypunct(tmp);
            this->_S_destroy_c_locale(tmp);
        }
    }
    // 00343944 D0 (char, false); w 0035b170
    virtual ~moneypunct_byname() {}
};

template <class C> class collate : public locale::facet {
public:
    typedef basic_string<C> string_type;
    __c_locale _M_c_locale_collate; // +0x08
    static locale::id id;

    explicit collate(size_t refs = 0) : facet(refs), _M_c_locale_collate(_S_get_c_locale()) {}
    explicit collate(__c_locale cloc, size_t refs = 0) : facet(refs), _M_c_locale_collate(_S_clone_c_locale(cloc)) {}

    int _M_compare(const C* one, const C* two) const throw();
    size_t _M_transform(C* to, const C* from, size_t n) const throw();

    int compare(const C* lo1, const C* hi1, const C* lo2, const C* hi2) const
    {
        return this->do_compare(lo1, hi1, lo2, hi2);
    }
    string_type transform(const C* lo, const C* hi) const { return this->do_transform(lo, hi); }
    // 00345d94 (char), 0035d4d0 (wchar_t)
    long hash(const C* lo, const C* hi) const { return this->do_hash(lo, hi); }

    virtual ~collate() { _S_destroy_c_locale(_M_c_locale_collate); }
    virtual int do_compare(const C* lo1, const C* hi1, const C* lo2, const C* hi2) const;
    virtual string_type do_transform(const C* lo, const C* hi) const;
    virtual long do_hash(const C* lo, const C* hi) const;
};

template <class C> class collate_byname : public collate<C> {
public:
    explicit collate_byname(const char* s, size_t refs = 0) : collate<C>(refs)
    {
        if (::strcmp(s, "C") != 0 && ::strcmp(s, "POSIX") != 0) {
            this->_S_destroy_c_locale(this->_M_c_locale_collate);
            this->_S_create_c_locale(this->_M_c_locale_collate, s);
        }
    }
    virtual ~collate_byname() {}
};

struct messages_base {
    typedef int catalog;
};

template <class C> class messages : public locale::facet, public messages_base {
public:
    typedef basic_string<C> string_type;
    __c_locale _M_c_locale_messages; // +0x08
    const char* _M_name_messages;    // +0x0c
    static locale::id id;

    explicit messages(size_t refs = 0) :
        facet(refs), _M_c_locale_messages(_S_get_c_locale()), _M_name_messages(_S_get_c_name())
    {
    }
    messages(__c_locale cloc, const char* s, size_t refs = 0);

    // public wrappers: 00345b1c / 00345b30 / 00345b64 (char), 0035d258 / 0035d26c / 0035d2a0 (wchar_t)
    catalog open(const string& s, const locale& loc) const { return this->do_open(s, loc); }
    string_type get(catalog c, int set, int msgid, const string_type& s) const
    {
        return this->do_get(c, set, msgid, s);
    }
    void close(catalog c) const { return this->do_close(c); }

    // 00345b78 (char), 0035d2b4 (wchar_t)
    const char* _M_convert_to_char(const string_type& msg) const
    {
        return reinterpret_cast<const char*>(msg.c_str());
    }
    // 00345b80 (char), 0035d2bc (wchar_t): the generic model returns an empty string.
    string_type _M_convert_from_char(char*) const { return string_type(); }

    // 003433b0 (landing pad 003433dc); w 0035abf4 (landing pad 0035ac20)
    virtual ~messages() { _S_destroy_c_locale(_M_c_locale_messages); }
    virtual catalog do_open(const string&, const locale&) const { return 0; }
    virtual string_type do_get(catalog, int, int, const string_type& dfault) const;
    virtual void do_close(catalog) const {}
};

template <class C> class messages_byname : public messages<C> {
public:
    explicit messages_byname(const char* s, size_t refs = 0);
    virtual ~messages_byname() {}
};

template <class C> struct __timepunct_cache : public locale::facet {
    const C* _M_date_format;          // +0x08
    const C* _M_date_era_format;
    const C* _M_time_format;
    const C* _M_time_era_format;
    const C* _M_date_time_format;
    const C* _M_date_time_era_format;
    const C* _M_am;
    const C* _M_pm;
    const C* _M_am_pm_format;
    const C* _M_day[7];
    const C* _M_aday[7];
    const C* _M_month[12];
    const C* _M_amonth[12];
    bool _M_allocated;

    __timepunct_cache(size_t refs = 0) :
        facet(refs), _M_date_format(0), _M_date_era_format(0), _M_time_format(0), _M_time_era_format(0),
        _M_date_time_format(0), _M_date_time_era_format(0), _M_am(0), _M_pm(0), _M_am_pm_format(0), _M_day(),
        _M_aday(), _M_month(), _M_amonth(), _M_allocated(false)
    {
    }
    // 00343290; w 0035aad4
    virtual ~__timepunct_cache() {}
};

template <class C> class __timepunct : public locale::facet {
public:
    typedef __timepunct_cache<C> __cache_type;
    __cache_type* _M_data;              // +0x08
    __c_locale _M_c_locale_timepunct;   // +0x0c
    const char* _M_name_timepunct;      // +0x10
    static locale::id id;

    explicit __timepunct(size_t refs = 0);
    explicit __timepunct(__cache_type* cache, size_t refs = 0);
    explicit __timepunct(__c_locale cloc, const char* s, size_t refs = 0);
    void _M_initialize_timepunct(__c_locale cloc = 0);
    void _M_put(C* s, size_t maxlen, const C* format, const struct tm* tm) const throw();
    virtual ~__timepunct();
};

// 003452d4 (char), 0035ca10 (wchar_t)
template <class C>
__timepunct<C>::__timepunct(size_t refs) :
    facet(refs), _M_data(0), _M_c_locale_timepunct(0), _M_name_timepunct(_S_get_c_name())
{
    _M_initialize_timepunct();
}

// 0034532c (char), 0035ca68 (wchar_t)
template <class C>
__timepunct<C>::__timepunct(__cache_type* cache, size_t refs) :
    facet(refs), _M_data(cache), _M_c_locale_timepunct(0), _M_name_timepunct(_S_get_c_name())
{
    _M_initialize_timepunct();
}

} // namespace zamf_rt
