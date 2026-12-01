// gnustl (gcc 4.6) num_get / num_put (bits/locale_facets.h, locale_facets.tcc) and money_get / money_put /
// time_get / time_put (bits/locale_facets_nonio.h, locale_facets_nonio.tcc), instantiated for char and wchar_t
// in facets_io.cpp.
#pragma once

#include "rt_ctype.h"
#include "rt_facets.h"
#include "rt_ios.h"

#include <time.h>

namespace zamf_rt {

template <typename F> struct __use_cache;

template <class C> struct __use_cache<__numpunct_cache<C>> {
    const __numpunct_cache<C>* operator()(const locale& loc) const;
};

template <class C, bool Intl> struct __use_cache<__moneypunct_cache<C, Intl>> {
    const __moneypunct_cache<C, Intl>* operator()(const locale& loc) const;
};

// the digits of v from the end of buf backwards; returns the count.
template <class C, class V> int __int_to_char(C* bufend, V v, const C* lit, ios_base::fmtflags flags, bool dec);

template <class C> C* __add_grouping(C* s, C sep, const char* gbeg, size_t gsize, const C* first, const C* last);

template <class C> struct __pad {
    static void _S_pad(ios_base& io, C fill, C* news, const C* olds, streamsize newlen, streamsize oldlen);
};

template <class C, class I = istreambuf_iterator<C>> class num_get : public locale::facet {
public:
    typedef C char_type;
    typedef I iter_type;

    static locale::id id;

    explicit num_get(size_t refs = 0) : facet(refs) {}

    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, bool& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, long& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, unsigned short& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, unsigned int& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, unsigned long& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, long long& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, unsigned long long& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, float& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, double& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, long double& v) const
    {
        return this->do_get(in, end, io, err, v);
    }
    iter_type get(iter_type in, iter_type end, ios_base& io, ios_base::iostate& err, void*& v) const
    {
        return this->do_get(in, end, io, err, v);
    }

protected:
    virtual ~num_get() {}

    iter_type _M_extract_float(iter_type, iter_type, ios_base&, ios_base::iostate&, string&) const;

    template <typename V> iter_type _M_extract_int(iter_type, iter_type, ios_base&, ios_base::iostate&, V&) const;

    // the position of c in the first len atoms, or -1.
    template <typename C2> int _M_find(const C2* zero, size_t len, C2 c) const
    {
        int ret = -1;
        if (len <= 10) {
            if (c >= C2('0') && c < C2(C2('0') + len))
                ret = c - C2('0');
        } else {
            if (c >= C2('0') && c <= C2('9'))
                ret = c - C2('0');
            else if (c >= C2('a') && c <= C2('f'))
                ret = 10 + (c - C2('a'));
            else if (c >= C2('A') && c <= C2('F'))
                ret = 10 + (c - C2('A'));
        }
        return ret;
    }

    virtual iter_type do_get(iter_type, iter_type, ios_base&, ios_base::iostate&, bool&) const;
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, long& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, unsigned short& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, unsigned int& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, unsigned long& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, long long& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err,
        unsigned long long& v) const
    {
        return _M_extract_int(beg, end, io, err, v);
    }
    virtual iter_type do_get(iter_type, iter_type, ios_base&, ios_base::iostate&, float&) const;
    virtual iter_type do_get(iter_type, iter_type, ios_base&, ios_base::iostate&, double&) const;
    virtual iter_type do_get(iter_type, iter_type, ios_base&, ios_base::iostate&, long double&) const;
    virtual iter_type do_get(iter_type, iter_type, ios_base&, ios_base::iostate&, void*&) const;
};

template <class C, class O = ostreambuf_iterator<C>> class num_put : public locale::facet {
public:
    typedef C char_type;
    typedef O iter_type;

    static locale::id id;

    explicit num_put(size_t refs = 0) : facet(refs) {}

    iter_type put(iter_type s, ios_base& io, char_type fill, bool v) const { return this->do_put(s, io, fill, v); }
    iter_type put(iter_type s, ios_base& io, char_type fill, long v) const { return this->do_put(s, io, fill, v); }
    iter_type put(iter_type s, ios_base& io, char_type fill, unsigned long v) const
    {
        return this->do_put(s, io, fill, v);
    }
    iter_type put(iter_type s, ios_base& io, char_type fill, long long v) const
    {
        return this->do_put(s, io, fill, v);
    }
    iter_type put(iter_type s, ios_base& io, char_type fill, unsigned long long v) const
    {
        return this->do_put(s, io, fill, v);
    }
    iter_type put(iter_type s, ios_base& io, char_type fill, double v) const { return this->do_put(s, io, fill, v); }
    iter_type put(iter_type s, ios_base& io, char_type fill, long double v) const
    {
        return this->do_put(s, io, fill, v);
    }
    iter_type put(iter_type s, ios_base& io, char_type fill, const void* v) const
    {
        return this->do_put(s, io, fill, v);
    }

protected:
    template <typename V> iter_type _M_insert_float(iter_type, ios_base& io, char_type fill, char mod, V v) const;

    void _M_group_float(const char* grouping, size_t grouping_size, char_type sep, const char_type* p,
        char_type* new_, char_type* cs, int& len) const;

    template <typename V> iter_type _M_insert_int(iter_type, ios_base& io, char_type fill, V v) const;

    void _M_group_int(const char* grouping, size_t grouping_size, char_type sep, ios_base& io, char_type* new_,
        char_type* cs, int& len) const;

    void _M_pad(char_type fill, streamsize w, ios_base& io, char_type* new_, const char_type* cs, int& len) const;

    virtual ~num_put() {}

    virtual iter_type do_put(iter_type, ios_base&, char_type, bool) const;
    virtual iter_type do_put(iter_type s, ios_base& io, char_type fill, long v) const
    {
        return _M_insert_int(s, io, fill, v);
    }
    virtual iter_type do_put(iter_type s, ios_base& io, char_type fill, unsigned long v) const
    {
        return _M_insert_int(s, io, fill, v);
    }
    virtual iter_type do_put(iter_type s, ios_base& io, char_type fill, long long v) const
    {
        return _M_insert_int(s, io, fill, v);
    }
    virtual iter_type do_put(iter_type s, ios_base& io, char_type fill, unsigned long long v) const
    {
        return _M_insert_int(s, io, fill, v);
    }
    virtual iter_type do_put(iter_type, ios_base&, char_type, double) const;
    virtual iter_type do_put(iter_type, ios_base&, char_type, long double) const;
    virtual iter_type do_put(iter_type, ios_base&, char_type, const void*) const;
};

template <class C, class I = istreambuf_iterator<C>> class money_get : public locale::facet {
public:
    typedef C char_type;
    typedef I iter_type;
    typedef basic_string<C> string_type;

    static locale::id id;

    explicit money_get(size_t refs = 0) : facet(refs) {}

    iter_type get(iter_type s, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
        long double& units) const
    {
        return this->do_get(s, end, intl, io, err, units);
    }
    iter_type get(iter_type s, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
        string_type& digits) const
    {
        return this->do_get(s, end, intl, io, err, digits);
    }

protected:
    virtual ~money_get() {}
    virtual iter_type do_get(iter_type s, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
        long double& units) const;
    virtual iter_type do_get(iter_type s, iter_type end, bool intl, ios_base& io, ios_base::iostate& err,
        string_type& digits) const;

    template <bool Intl> iter_type _M_extract(iter_type s, iter_type end, ios_base& io, ios_base::iostate& err,
        string& digits) const;
};

template <class C, class O = ostreambuf_iterator<C>> class money_put : public locale::facet {
public:
    typedef C char_type;
    typedef O iter_type;
    typedef basic_string<C> string_type;

    static locale::id id;

    explicit money_put(size_t refs = 0) : facet(refs) {}

    iter_type put(iter_type s, bool intl, ios_base& io, char_type fill, long double units) const
    {
        return this->do_put(s, intl, io, fill, units);
    }
    iter_type put(iter_type s, bool intl, ios_base& io, char_type fill, const string_type& digits) const
    {
        return this->do_put(s, intl, io, fill, digits);
    }

protected:
    virtual ~money_put() {}
    virtual iter_type do_put(iter_type s, bool intl, ios_base& io, char_type fill, long double units) const;
    virtual iter_type do_put(iter_type s, bool intl, ios_base& io, char_type fill, const string_type& digits) const;

    template <bool Intl> iter_type _M_insert(iter_type s, ios_base& io, char_type fill,
        const string_type& digits) const;
};

class time_base {
public:
    enum dateorder { no_order, dmy, mdy, ymd, ydm };
};

template <class C, class I = istreambuf_iterator<C>> class time_get : public locale::facet, public time_base {
public:
    typedef C char_type;
    typedef I iter_type;
    typedef basic_string<C> string_type;

    static locale::id id;

    explicit time_get(size_t refs = 0) : facet(refs) {}

    dateorder date_order() const { return this->do_date_order(); }
    iter_type get_time(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
    {
        return this->do_get_time(beg, end, io, err, tm);
    }
    iter_type get_date(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
    {
        return this->do_get_date(beg, end, io, err, tm);
    }
    iter_type get_weekday(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
    {
        return this->do_get_weekday(beg, end, io, err, tm);
    }
    iter_type get_monthname(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
    {
        return this->do_get_monthname(beg, end, io, err, tm);
    }
    iter_type get_year(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const
    {
        return this->do_get_year(beg, end, io, err, tm);
    }

protected:
    virtual ~time_get() {}
    virtual dateorder do_date_order() const;
    virtual iter_type do_get_time(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const;
    virtual iter_type do_get_date(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const;
    virtual iter_type do_get_weekday(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err,
        tm* tm) const;
    virtual iter_type do_get_monthname(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err,
        tm* tm) const;
    virtual iter_type do_get_year(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm) const;

    iter_type _M_extract_num(iter_type beg, iter_type end, int& member, int min, int max, size_t len, ios_base& io,
        ios_base::iostate& err) const;
    iter_type _M_extract_name(iter_type beg, iter_type end, int& member, const C** names, size_t indexlen,
        ios_base& io, ios_base::iostate& err) const;
    iter_type _M_extract_wday_or_month(iter_type beg, iter_type end, int& member, const C** names,
        size_t indexlen, ios_base& io, ios_base::iostate& err) const;
    iter_type _M_extract_via_format(iter_type beg, iter_type end, ios_base& io, ios_base::iostate& err, tm* tm,
        const C* format) const;
};

template <class C, class I = istreambuf_iterator<C>> class time_get_byname : public time_get<C, I> {
public:
    explicit time_get_byname(const char*, size_t refs = 0) : time_get<C, I>(refs) {}

protected:
    virtual ~time_get_byname() {}
};

template <class C, class O = ostreambuf_iterator<C>> class time_put : public locale::facet {
public:
    typedef C char_type;
    typedef O iter_type;

    static locale::id id;

    explicit time_put(size_t refs = 0) : facet(refs) {}

    iter_type put(iter_type s, ios_base& io, char_type fill, const tm* tm, const C* beg, const C* end) const;
    iter_type put(iter_type s, ios_base& io, char_type fill, const tm* tm, char format, char mod = 0) const
    {
        return this->do_put(s, io, fill, tm, format, mod);
    }

protected:
    virtual ~time_put() {}
    virtual iter_type do_put(iter_type s, ios_base& io, char_type fill, const tm* tm, char format, char mod) const;
};

template <class C, class O = ostreambuf_iterator<C>> class time_put_byname : public time_put<C, O> {
public:
    explicit time_put_byname(const char*, size_t refs = 0) : time_put<C, O>(refs) {}

protected:
    virtual ~time_put_byname() {}
};

} // namespace zamf_rt
