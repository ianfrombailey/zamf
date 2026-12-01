// gnustl (gcc 4.6) locale.cc and the generic c_locale.cc: locale, locale::facet, locale::id, locale::_Impl.
#include "rt_locale.h"
#include "rt_ctype.h"
#include "rt_facets.h"
#include "rt_facets_io.h"

#include <new>
#include <string.h>
#include <locale.h>

namespace zamf_rt {

// 003f8708
static const char* const s_categoryNames[locale::_S_categories_size] = {
    "LC_CTYPE", "LC_NUMERIC", "LC_COLLATE", "LC_TIME", "LC_MONETARY", "LC_MESSAGES",
};
const char* const* const locale::_S_categories = s_categoryNames;

// 0045323c
__c_locale locale::facet::_S_c_locale;
// 003ced7c
const char locale::facet::_S_c_name[2] = "C";
// 00453234
_Atomic_word locale::id::_S_refcount;

// the cache mutex: 00453238, its guard 00453240.
static __mutex& L_GetLocaleCacheMutex()
{
    static __mutex locale_cache_mutex;
    return locale_cache_mutex;
}

// 00330bf8
locale::facet::~facet() {}

// 00330ce8
locale::locale(const locale& other) throw() : _M_impl(other._M_impl)
{
    _M_impl->_M_add_reference();
}

// 00330d0c
locale::locale(_Impl* ip) throw() : _M_impl(ip) {}

// 003313c0
locale::~locale() throw()
{
    _M_impl->_M_remove_reference();
}

// 00331358
const locale& locale::operator=(const locale& other) throw()
{
    other._M_impl->_M_add_reference();
    _M_impl->_M_remove_reference();
    _M_impl = other._M_impl;
    return *this;
}

// 00330d14 (+ landing pad 00330f88)
string locale::name() const
{
    string ret;
    if (!_M_impl->_M_names[0])
        ret.assign(1, '*');
    else if (_M_impl->_M_check_same_name())
        ret = _M_impl->_M_names[0];
    else {
        ret.reserve(128);
        ret += _S_categories[0];
        ret += '=';
        ret += _M_impl->_M_names[0];
        for (size_t i = 1; i < _S_categories_size; ++i) {
            ret += ';';
            ret += _S_categories[i];
            ret += '=';
            ret += _M_impl->_M_names[i];
        }
    }
    return ret;
}

// 003311a4
void locale::facet::_S_initialize_once()
{
    // initialize the underlying locale model.
    _S_create_c_locale(_S_c_locale, _S_c_name);
}

// 003311c4
__c_locale locale::facet::_S_get_c_locale()
{
    if (!_S_c_locale)
        _S_initialize_once();
    return _S_c_locale;
}

// 003311ec
const char* locale::facet::_S_get_c_name() throw()
{
    return _S_c_name;
}

// 003311fc (landing pads 0033132c, 00331338, 00331344)
locale::_Impl::~_Impl() throw()
{
    if (_M_facets)
        for (size_t i = 0; i < _M_facets_size; ++i)
            if (_M_facets[i])
                _M_facets[i]->_M_remove_reference();
    delete[] _M_facets;

    if (_M_caches)
        for (size_t i = 0; i < _M_facets_size; ++i)
            if (_M_caches[i])
                _M_caches[i]->_M_remove_reference();
    delete[] _M_caches;

    if (_M_names)
        for (size_t i = 0; i < _S_categories_size; ++i)
            delete[] _M_names[i];
    delete[] _M_names;
}

// 00331408 (landing pad 0033156c)
locale::_Impl::_Impl(const _Impl& imp, size_t refs) :
    _M_refcount(refs), _M_facets(0), _M_facets_size(imp._M_facets_size), _M_caches(0), _M_names(0)
{
    try {
        _M_facets = new const facet*[_M_facets_size];
        for (size_t i = 0; i < _M_facets_size; ++i) {
            _M_facets[i] = imp._M_facets[i];
            if (_M_facets[i])
                _M_facets[i]->_M_add_reference();
        }
        _M_caches = new const facet*[_M_facets_size];
        for (size_t i = 0; i < _M_facets_size; ++i) {
            _M_caches[i] = imp._M_caches[i];
            if (_M_caches[i])
                _M_caches[i]->_M_add_reference();
        }
        _M_names = new char*[_S_categories_size];
        for (size_t i = 0; i < _S_categories_size; ++i)
            _M_names[i] = 0;

        // name the categories.
        for (size_t i = 0; i < _S_categories_size && imp._M_names[i]; ++i) {
            const size_t len = ::strlen(imp._M_names[i]) + 1;
            _M_names[i] = new char[len];
            ::memcpy(_M_names[i], imp._M_names[i], len);
        }
    } catch (...) {
        this->~_Impl();
        throw;
    }
}

// 00331584
void locale::_Impl::_M_install_cache(const facet* cache, size_t index)
{
    __scoped_lock sentry(L_GetLocaleCacheMutex());
    if (_M_caches[index] != 0) {
        // some other thread got in first.
        delete cache;
    } else {
        cache->_M_add_reference();
        _M_caches[index] = cache;
    }
}

// 00331728
size_t locale::id::_M_id() const throw()
{
    if (!_M_index)
        _M_index = 1 + __sync_fetch_and_add_4(&_S_refcount, 1);
    return _M_index - 1;
}

// 00331760 (landing pad 00331944)
void locale::_Impl::_M_install_facet(const locale::id* idp, const facet* fp)
{
    if (fp) {
        size_t index = idp->_M_id();

        // check size of facet vector to ensure adequate room.
        if (index > _M_facets_size - 1) {
            const size_t newSize = index + 4;

            // new facet array.
            const facet** oldf = _M_facets;
            const facet** newf = new const facet*[newSize];
            for (size_t i = 0; i < _M_facets_size; ++i)
                newf[i] = _M_facets[i];
            for (size_t i = _M_facets_size; i < newSize; ++i)
                newf[i] = 0;

            // new cache array.
            const facet** oldc = _M_caches;
            const facet** newc;
            try {
                newc = new const facet*[newSize];
            } catch (...) {
                delete[] newf;
                throw;
            }
            for (size_t i = 0; i < _M_facets_size; ++i)
                newc[i] = _M_caches[i];
            for (size_t i = _M_facets_size; i < newSize; ++i)
                newc[i] = 0;

            _M_facets_size = newSize;
            _M_facets = newf;
            _M_caches = newc;
            delete[] oldf;
            delete[] oldc;
        }

        fp->_M_add_reference();
        const facet*& fpr = _M_facets[index];
        if (fpr)
            fpr->_M_remove_reference();
        fpr = fp;

        // drop every cache: some may now be wrong.
        for (size_t i = 0; i < _M_facets_size; ++i) {
            const facet* cpr = _M_caches[i];
            if (cpr) {
                cpr->_M_remove_reference();
                _M_caches[i] = 0;
            }
        }
    }
}

} // namespace zamf_rt

// locale_init.cc

namespace zamf_rt {

// 00453248, 0045324c, 00453244
locale::_Impl* locale::_S_classic;
locale::_Impl* locale::_S_global;
pthread_once_t locale::_S_once = PTHREAD_ONCE_INIT;

// the global locale mutex: 00453f20, its guard 0045344c.
static __mutex& L_GetLocaleMutex()
{
    static __mutex locale_mutex;
    return locale_mutex;
}

// static storage for the classic locale (004538c4) and its _Impl (004538f4).
alignas(locale) static char s_cLocale[sizeof(locale)];
alignas(locale::_Impl) static char s_cLocaleImpl[sizeof(locale::_Impl)];

// 00332938
locale::locale() throw() : _M_impl(0)
{
    _S_initialize();

    // the "C" locale needs no lock: its refcount only counts up.
    _M_impl = _S_global;
    if (_M_impl == _S_classic)
        _M_impl->_M_add_reference();
    else {
        __scoped_lock sentry(L_GetLocaleMutex());
        _S_global->_M_add_reference();
        _M_impl = _S_global;
    }
}

// 00332aa4 (landing pads 00332c20, 00332c70)
locale locale::global(const locale& other)
{
    _S_initialize();
    _Impl* old;
    {
        __scoped_lock sentry(L_GetLocaleMutex());
        old = _S_global;
        other._M_impl->_M_add_reference();
        _S_global = other._M_impl;
        const string otherName = other.name();
        if (otherName.compare("*") != 0)
            ::setlocale(LC_ALL, otherName.c_str());
    }
    // one reference dropped for the swap, one added by the return: no net change.
    return locale(old);
}

// 00332904
const locale& locale::classic()
{
    _S_initialize();
    return *(new (&s_cLocale) locale(_S_classic));
}

// 00332884
void locale::_S_initialize_once() throw()
{
    // 2 references: classic and global.
    _S_classic = new (&s_cLocaleImpl) _Impl(2);
    _S_global = _S_classic;
}

// 003328c4
void locale::_S_initialize()
{
    pthread_once(&_S_once, _S_initialize_once);
    if (!_S_classic)
        _S_initialize_once();
}

// locale_init.cc: static storage for the "C" locale and its facets, never destroyed
enum { L_NUM_FACETS = 28 }; // _GLIBCXX_NUM_FACETS with wchar_t
#define RT_STORE(name, ...) alignas(__VA_ARGS__) static char s_##name[sizeof(__VA_ARGS__)]
RT_STORE(facet_vec, const locale::facet* [L_NUM_FACETS]);
RT_STORE(cache_vec, const locale::facet* [L_NUM_FACETS]);
RT_STORE(name_vec, char* [locale::_S_categories_size]);
static char s_name_c[locale::_S_categories_size][2];
RT_STORE(ctype_c, ctype<char>);
RT_STORE(codecvt_c, codecvt<char, char, mbstate_t>);
RT_STORE(numpunct_cache_c, __numpunct_cache<char>);
RT_STORE(numpunct_c, numpunct<char>);
RT_STORE(num_get_c, num_get<char>);
RT_STORE(num_put_c, num_put<char>);
RT_STORE(collate_c, collate<char>);
RT_STORE(moneypunct_cache_cf, __moneypunct_cache<char, false>);
RT_STORE(moneypunct_cf, moneypunct<char, false>);
RT_STORE(moneypunct_cache_ct, __moneypunct_cache<char, true>);
RT_STORE(moneypunct_ct, moneypunct<char, true>);
RT_STORE(money_get_c, money_get<char>);
RT_STORE(money_put_c, money_put<char>);
RT_STORE(timepunct_cache_c, __timepunct_cache<char>);
RT_STORE(timepunct_c, __timepunct<char>);
RT_STORE(time_get_c, time_get<char>);
RT_STORE(time_put_c, time_put<char>);
RT_STORE(messages_c, messages<char>);
RT_STORE(ctype_w, ctype<wchar_t>);
RT_STORE(codecvt_w, codecvt<wchar_t, char, mbstate_t>);
RT_STORE(numpunct_cache_w, __numpunct_cache<wchar_t>);
RT_STORE(numpunct_w, numpunct<wchar_t>);
RT_STORE(num_get_w, num_get<wchar_t>);
RT_STORE(num_put_w, num_put<wchar_t>);
RT_STORE(collate_w, collate<wchar_t>);
RT_STORE(moneypunct_cache_wf, __moneypunct_cache<wchar_t, false>);
RT_STORE(moneypunct_wf, moneypunct<wchar_t, false>);
RT_STORE(moneypunct_cache_wt, __moneypunct_cache<wchar_t, true>);
RT_STORE(moneypunct_wt, moneypunct<wchar_t, true>);
RT_STORE(money_get_w, money_get<wchar_t>);
RT_STORE(money_put_w, money_put<wchar_t>);
RT_STORE(timepunct_cache_w, __timepunct_cache<wchar_t>);
RT_STORE(timepunct_w, __timepunct<wchar_t>);
RT_STORE(time_get_w, time_get<wchar_t>);
RT_STORE(time_put_w, time_put<wchar_t>);
RT_STORE(messages_w, messages<wchar_t>);
#undef RT_STORE

// locale::_Impl::_M_init_facet
template <class F> static void L_InitFacet(locale::_Impl* impl, F* facet)
{
    impl->_M_install_facet(&F::id, facet);
}

// 00331a20 (+ landing pads 003325a4, 003325d0, 003325d8, 003325f0): the classic "C" locale. Every facet is
// built with refs 1 (caches with 2) so destroying the locale never deletes them.
locale::_Impl::_Impl(size_t refs) throw() :
    _M_refcount(refs), _M_facets(0), _M_facets_size(L_NUM_FACETS), _M_caches(0), _M_names(0)
{
    _M_facets = new (s_facet_vec) const facet*[_M_facets_size];
    _M_caches = new (s_cache_vec) const facet*[_M_facets_size];
    for (size_t i = 0; i < _M_facets_size; ++i)
        _M_facets[i] = _M_caches[i] = 0;

    // name the categories
    _M_names = new (s_name_vec) char*[_S_categories_size];
    _M_names[0] = new (&s_name_c[0]) char[2];
    memcpy(_M_names[0], locale::facet::_S_get_c_name(), 2);
    for (size_t j = 1; j < _S_categories_size; ++j)
        _M_names[j] = 0;

    L_InitFacet(this, new (s_ctype_c) zamf_rt::ctype<char>(0, false, 1));
    L_InitFacet(this, new (s_codecvt_c) codecvt<char, char, mbstate_t>(1));

    __numpunct_cache<char>* npc = new (s_numpunct_cache_c) __numpunct_cache<char>(2);
    L_InitFacet(this, new (s_numpunct_c) numpunct<char>(npc, 1));

    L_InitFacet(this, new (s_num_get_c) num_get<char>(1));
    L_InitFacet(this, new (s_num_put_c) num_put<char>(1));
    L_InitFacet(this, new (s_collate_c) zamf_rt::collate<char>(1));

    __moneypunct_cache<char, false>* mpcf = new (s_moneypunct_cache_cf) __moneypunct_cache<char, false>(2);
    L_InitFacet(this, new (s_moneypunct_cf) moneypunct<char, false>(mpcf, 1));
    __moneypunct_cache<char, true>* mpct = new (s_moneypunct_cache_ct) __moneypunct_cache<char, true>(2);
    L_InitFacet(this, new (s_moneypunct_ct) moneypunct<char, true>(mpct, 1));

    L_InitFacet(this, new (s_money_get_c) money_get<char>(1));
    L_InitFacet(this, new (s_money_put_c) money_put<char>(1));

    __timepunct_cache<char>* tpc = new (s_timepunct_cache_c) __timepunct_cache<char>(2);
    L_InitFacet(this, new (s_timepunct_c) __timepunct<char>(tpc, 1));

    L_InitFacet(this, new (s_time_get_c) time_get<char>(1));
    L_InitFacet(this, new (s_time_put_c) time_put<char>(1));

    L_InitFacet(this, new (s_messages_c) zamf_rt::messages<char>(1));

    L_InitFacet(this, new (s_ctype_w) zamf_rt::ctype<wchar_t>(1));
    L_InitFacet(this, new (s_codecvt_w) codecvt<wchar_t, char, mbstate_t>(1));

    __numpunct_cache<wchar_t>* npw = new (s_numpunct_cache_w) __numpunct_cache<wchar_t>(2);
    L_InitFacet(this, new (s_numpunct_w) numpunct<wchar_t>(npw, 1));

    L_InitFacet(this, new (s_num_get_w) num_get<wchar_t>(1));
    L_InitFacet(this, new (s_num_put_w) num_put<wchar_t>(1));
    L_InitFacet(this, new (s_collate_w) zamf_rt::collate<wchar_t>(1));

    __moneypunct_cache<wchar_t, false>* mpwf = new (s_moneypunct_cache_wf) __moneypunct_cache<wchar_t, false>(2);
    L_InitFacet(this, new (s_moneypunct_wf) moneypunct<wchar_t, false>(mpwf, 1));
    __moneypunct_cache<wchar_t, true>* mpwt = new (s_moneypunct_cache_wt) __moneypunct_cache<wchar_t, true>(2);
    L_InitFacet(this, new (s_moneypunct_wt) moneypunct<wchar_t, true>(mpwt, 1));

    L_InitFacet(this, new (s_money_get_w) money_get<wchar_t>(1));
    L_InitFacet(this, new (s_money_put_w) money_put<wchar_t>(1));

    __timepunct_cache<wchar_t>* tpw = new (s_timepunct_cache_w) __timepunct_cache<wchar_t>(2);
    L_InitFacet(this, new (s_timepunct_w) __timepunct<wchar_t>(tpw, 1));

    L_InitFacet(this, new (s_time_get_w) time_get<wchar_t>(1));
    L_InitFacet(this, new (s_time_put_w) time_put<wchar_t>(1));

    L_InitFacet(this, new (s_messages_w) zamf_rt::messages<wchar_t>(1));

    // safe to pre-cache now that every facet is installed
    _M_caches[numpunct<char>::id._M_id()] = npc;
    _M_caches[moneypunct<char, false>::id._M_id()] = mpcf;
    _M_caches[moneypunct<char, true>::id._M_id()] = mpct;
    _M_caches[__timepunct<char>::id._M_id()] = tpc;
    _M_caches[numpunct<wchar_t>::id._M_id()] = npw;
    _M_caches[moneypunct<wchar_t, false>::id._M_id()] = mpwf;
    _M_caches[moneypunct<wchar_t, true>::id._M_id()] = mpwt;
    _M_caches[__timepunct<wchar_t>::id._M_id()] = tpw;
}

} // namespace zamf_rt
