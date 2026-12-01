// gnustl (gcc 4.6) locale core: bits/locale_classes.h, locale.cc, locale_init.cc.
#pragma once

#include "rt_exception.h"
#include "Decomp.h"
#include <pthread.h>

namespace zamf_rt {

// the generic "C" locale model: __c_locale is a plain pointer.
typedef int* __c_locale;

// bits/ios_base.h stream state bits.
enum _Ios_Iostate { _S_goodbit = 0, _S_badbit = 1L << 0, _S_eofbit = 1L << 1, _S_failbit = 1L << 2,
                    _S_ios_iostate_end = 1L << 16 };

template <class T> void __convert_to_v(const char* s, T& v, _Ios_Iostate& err, const __c_locale& cloc) throw();

class locale {
public:
    typedef int category;
    class facet;
    class id;
    class _Impl;

    static const category none = 0;
    static const category ctype = 1L << 0;
    static const category numeric = 1L << 1;
    static const category collate = 1L << 2;
    static const category time = 1L << 3;
    static const category monetary = 1L << 4;
    static const category messages = 1L << 5;
    static const category all = (ctype | numeric | collate | time | monetary | messages);

    locale() throw();
    locale(const locale& other) throw();
    explicit locale(_Impl* ip) throw();
    ~locale() throw();
    const locale& operator=(const locale& other) throw();
    string name() const;
    static locale global(const locale& other);
    static const locale& classic();

    static void _S_initialize();
    static void _S_initialize_once() throw();

    _Impl* _M_impl; // +0x00

    // category_names at 003f8708: "LC_CTYPE", "LC_NUMERIC", ...
    static const char* const* const _S_categories;
    static const size_t _S_categories_size = 6;
    static _Impl* _S_classic;
    static _Impl* _S_global;
    static pthread_once_t _S_once;
};

class locale::facet {
public:
    _Atomic_word _M_refcount; // +0x04 (after the vptr)

    static __c_locale _S_c_locale;
    static const char _S_c_name[2];

    explicit facet(size_t refs = 0) throw() : _M_refcount(refs ? 1 : 0) {}
    virtual ~facet();

    static void _S_create_c_locale(__c_locale& cloc, const char* s, __c_locale old = 0);
    static __c_locale _S_clone_c_locale(__c_locale& cloc) throw();
    static void _S_destroy_c_locale(__c_locale& cloc);
    static __c_locale _S_lc_ctype_c_locale(__c_locale cloc, const char* s);
    static __c_locale _S_get_c_locale();
    static const char* _S_get_c_name() throw();
    static void _S_initialize_once();

    void _M_add_reference() const throw() { __sync_fetch_and_add_4((int*)&_M_refcount, 1); }
    void _M_remove_reference() const throw()
    {
        if (__sync_fetch_and_add_4((int*)&_M_refcount, -1) == 1) {
            try {
                delete this;
            } catch (...) {
            }
        }
    }
};

class locale::id {
public:
    mutable size_t _M_index; // +0x00
    static _Atomic_word _S_refcount;
    id() {}
    size_t _M_id() const throw();
};

class locale::_Impl {
public:
    _Atomic_word _M_refcount; // +0x00
    const facet** _M_facets;  // +0x04
    size_t _M_facets_size;    // +0x08
    const facet** _M_caches;  // +0x0c
    char** _M_names;          // +0x10

    explicit _Impl(size_t refs) throw();
    _Impl(const _Impl& imp, size_t refs);
    ~_Impl() throw();

    void _M_add_reference() throw() { __sync_fetch_and_add_4(&_M_refcount, 1); }
    void _M_remove_reference() throw()
    {
        if (__sync_fetch_and_add_4(&_M_refcount, -1) == 1) {
            try {
                delete this;
            } catch (...) {
            }
        }
    }
    bool _M_check_same_name()
    {
        bool ret = true;
        if (_M_names[1])
            // we must actually compare all the _M_names: can be all equal!
            for (size_t i = 0; ret && i < locale::_S_categories_size - 1; ++i)
                ret = ::strcmp(_M_names[i], _M_names[i + 1]) == 0;
        return ret;
    }
    void _M_install_facet(const locale::id* idp, const facet* fp);
    void _M_install_cache(const facet* cache, size_t index);
};
CHECK_OFFSET(locale::_Impl, _M_names, 0x10);

// __gnu_cxx::__mutex and its errors (ext/concurrence.h).
class __concurrence_lock_error : public exception {
public:
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_lock_error"; }
};
class __concurrence_unlock_error : public exception {
public:
    virtual const char* what() const throw() { return "__gnu_cxx::__concurrence_unlock_error"; }
};
class __mutex {
public:
    pthread_mutex_t _M_mutex;
    __mutex() { pthread_mutex_init(&_M_mutex, nullptr); }
    void lock()
    {
        if (pthread_mutex_lock(&_M_mutex) != 0)
            throw __concurrence_lock_error();
    }
    void unlock()
    {
        if (pthread_mutex_unlock(&_M_mutex) != 0)
            throw __concurrence_unlock_error();
    }
};
class __scoped_lock {
public:
    __mutex& _M_device;
    explicit __scoped_lock(__mutex& name) : _M_device(name) { _M_device.lock(); }
    ~__scoped_lock() noexcept(false) { _M_device.unlock(); }
};

// one instance per facet type in the binary (locale-inst.cc)
template <class F> bool has_facet(const locale& loc) throw()
{
    const size_t i = F::id._M_id();
    const locale::facet** facets = loc._M_impl->_M_facets;
    return i < loc._M_impl->_M_facets_size && dynamic_cast<const F*>(facets[i]);
}

template <class F> const F& use_facet(const locale& loc)
{
    const size_t i = F::id._M_id();
    const locale::facet** facets = loc._M_impl->_M_facets;
    if (i >= loc._M_impl->_M_facets_size || !facets[i])
        __throw_bad_cast();
    return dynamic_cast<const F&>(*facets[i]);
}

} // namespace zamf_rt
