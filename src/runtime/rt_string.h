// gnustl (gcc 4.6) copy on write basic_string: bits/basic_string.h and basic_string.tcc.
#pragma once

#include "rt.h"

#include <string.h>
#include <wchar.h>
#include <new>
#include <initializer_list>

namespace zamf_rt {

void __throw_length_error(const char* s);
void __throw_out_of_range(const char* s);
void __throw_logic_error(const char* s);

template <class C> struct char_traits;

template <> struct char_traits<char> {
    typedef char char_type;
    static size_t length(const char* s) { return ::strlen(s); }
    static int compare(const char* a, const char* b, size_t n) { return ::memcmp(a, b, n); }
    static char* copy(char* d, const char* s, size_t n) { return (char*)::memcpy(d, s, n); }
    static char* move(char* d, const char* s, size_t n) { return (char*)::memmove(d, s, n); }
    static char* assign(char* d, size_t n, char c) { return (char*)::memset(d, c, n); }
    static void assign(char& d, const char& s) { d = s; }
    static const char* find(const char* s, size_t n, const char& c) { return (const char*)::memchr(s, c, n); }
    static bool eq(const char& a, const char& b) { return (unsigned char)a == (unsigned char)b; }
};

// wchar_t traits: gcc calls the wmem* functions (bionic), one-element copies are inlined.
template <> struct char_traits<wchar_t> {
    typedef wchar_t char_type;
    static size_t length(const wchar_t* s) { return ::wcslen(s); }
    static int compare(const wchar_t* a, const wchar_t* b, size_t n) { return ::wmemcmp(a, b, n); }
    static wchar_t* copy(wchar_t* d, const wchar_t* s, size_t n) { return ::wmemcpy(d, s, n); }
    static wchar_t* move(wchar_t* d, const wchar_t* s, size_t n) { return ::wmemmove(d, s, n); }
    static wchar_t* assign(wchar_t* d, size_t n, wchar_t c) { return ::wmemset(d, c, n); }
    static void assign(wchar_t& d, const wchar_t& s) { d = s; }
    static const wchar_t* find(const wchar_t* s, size_t n, const wchar_t& c) { return ::wmemchr(s, c, n); }
    static bool eq(const wchar_t& a, const wchar_t& b) { return a == b; }
};

template <class C> struct allocator {};

// __gnu_cxx::__normal_iterator: a wrapped pointer, the string's iterator type.
// std::reverse_iterator: only the wrapped iterator (rbegin/rend return it through a hidden pointer).
template <class It> struct reverse_iterator {
    It current;
    explicit reverse_iterator(It x) : current(x) {}
};

template <class P> struct __normal_iterator {
    P _M_current;
    explicit __normal_iterator(P p) : _M_current(p) {}
    P base() const { return _M_current; }
};
template <class P> bool operator==(const __normal_iterator<P>& a, const __normal_iterator<P>& b)
{
    return a._M_current == b._M_current;
}
template <class P> size_t operator-(const __normal_iterator<P>& a, const __normal_iterator<P>& b)
{
    return (size_t)(a._M_current - b._M_current);
}
// only real pointers are checked for null in _S_construct.
template <class P> bool __is_null_pointer(P* p) { return p == nullptr; }
template <class It> bool __is_null_pointer(It) { return false; }
template <class P> P __iter_ptr(P p) { return p; }
template <class P> P __iter_ptr(__normal_iterator<P> it) { return it._M_current; }

template <class C, class T = char_traits<C>, class A = allocator<C>> class basic_string {
public:
    typedef size_t size_type;
    static const size_type npos = (size_type)-1;

    struct _Rep_base {
        size_type _M_length;
        size_type _M_capacity;
        _Atomic_word _M_refcount;
    };

    struct _Rep : _Rep_base {
        static const size_type _S_max_size = (((npos - sizeof(_Rep_base)) / sizeof(C)) - 1) / 4;
        static const C _S_terminal;
        static size_type _S_empty_rep_storage[];

        static _Rep& _S_empty_rep() { return *(_Rep*)(void*)&_S_empty_rep_storage; }
        bool _M_is_leaked() const { return this->_M_refcount < 0; }
        bool _M_is_shared() const { return this->_M_refcount > 0; }
        void _M_set_leaked() { this->_M_refcount = -1; }
        void _M_set_sharable() { this->_M_refcount = 0; }
        void _M_set_length_and_sharable(size_type n)
        {
            if (this != &_S_empty_rep()) {
                this->_M_set_sharable();
                this->_M_length = n;
                T::assign(this->_M_refdata()[n], _S_terminal);
            }
        }
        C* _M_refdata() { return (C*)(this + 1); }
        C* _M_grab(const A& a1, const A& a2) { return !_M_is_leaked() ? _M_refcopy() : _M_clone(a1); }

        static _Rep* _S_create(size_type capacity, size_type oldCapacity, const A& a);
        void _M_dispose_part(const A& a);
        // 00358df4, w 0036ad1c
        void _M_dispose(const A& a)
        {
            if (this != &_S_empty_rep())
                _M_dispose_part(a);
        }
        void _M_destroy(const A& a) { ::operator delete(this); }
        C* _M_refcopy()
        {
            if (this != &_S_empty_rep())
                __sync_fetch_and_add_4(&this->_M_refcount, 1);
            return _M_refdata();
        }
        C* _M_clone(const A& a, size_type res = 0);
    };

    C* _M_p; // the data, just after the _Rep

    C* _M_data() const { return _M_p; }
    C* _M_data(C* p) { return (_M_p = p); }
    _Rep* _M_rep() const { return &((_Rep*)_M_data())[-1]; }
    C* _M_ibegin() const { return _M_data(); }
    // 003582c0
    static int _S_compare(size_type n1, size_type n2)
    {
        const ptrdiff_t d = ptrdiff_t(n1 - n2);
        if (d > 0x7fffffff)
            return 0x7fffffff;
        if (d < -0x7fffffff - 1)
            return -0x7fffffff - 1;
        return int(d);
    }
    C* _M_iend() const { return _M_data() + this->size(); }
    void _M_leak()
    {
        if (!_M_rep()->_M_is_leaked())
            _M_leak_hard();
    }
    // 00358174, w 0036a008
    size_type _M_check(size_type pos, const char* s) const
    {
        if (pos > this->size())
            __throw_out_of_range(s);
        return pos;
    }
    void _M_check_length(size_type n1, size_type n2, const char* s) const
    {
        if (this->max_size() - (this->size() - n1) < n2)
            __throw_length_error(s);
    }
    size_type _M_limit(size_type pos, size_type off) const
    {
        const bool testoff = off < this->size() - pos;
        return testoff ? off : this->size() - pos;
    }
    // 003581d8, w 0036a06c
    bool _M_disjunct(const C* s) const { return s < _M_data() || _M_data() + this->size() < s; }
    // 00358204, w 0036a098
    static void _M_copy(C* d, const C* s, size_type n)
    {
        if (n == 1)
            T::assign(*d, *s);
        else
            T::copy(d, s, n);
    }
    // 0035821c, w 0036a0b0
    static void _M_move(C* d, const C* s, size_type n)
    {
        if (n == 1)
            T::assign(*d, *s);
        else
            T::move(d, s, n);
    }
    static void _M_assign(C* d, size_type n, C c)
    {
        if (n == 1)
            T::assign(*d, c);
        else
            T::assign(d, n, c);
    }
    static _Rep& _S_empty_rep() { return _Rep::_S_empty_rep(); }

    void _M_mutate(size_type pos, size_type len1, size_type len2);
    void _M_leak_hard();

    template <class It> static C* _S_construct(It beg, It end, const A& a);
    static C* _S_construct(size_type n, C c, const A& a);

    basic_string() : _M_p(_S_empty_rep()._M_refdata()) {}
    explicit basic_string(const A& a);
    basic_string(const basic_string& str);
    basic_string(const basic_string& str, size_type pos, size_type n = npos);
    basic_string(const basic_string& str, size_type pos, size_type n, const A& a);
    // 0035a578, w 0036c4d0
    basic_string(const C* s, size_type n, const A& a = A());
    basic_string(const C* s, const A& a = A());
    basic_string(size_type n, C c, const A& a = A());
    // 0035a208, 0035a2f8, 0035a4d4; w 0036c158, 0036c24c, 0036c42c
    template <class It> basic_string(It beg, It end, const A& a = A()) : _M_p(_S_construct(beg, end, a)) {}
    // 0035a4fc, w 0036c454
    basic_string(std::initializer_list<C> l, const A& a = A()) : _M_p(_S_construct(l.begin(), l.end(), a)) {}
    // 00358e0c, w 0036ad34
    ~basic_string() { _M_rep()->_M_dispose(A()); }
    // 00359130, w 0036b060
    // w 0036b2a4
    basic_string& operator=(C c)
    {
        this->assign(1, c);
        return *this;
    }
    basic_string& operator=(const C* s) { return this->assign(s); }
    // 00359198
    basic_string& operator=(std::initializer_list<C> l)
    {
        this->assign(l.begin(), l.size());
        return *this;
    }
    // 00359ce4, w 0036bc34
    basic_string& operator+=(const C* s) { return this->append(s); }
    // 00359ee8
    basic_string& operator+=(C c)
    {
        this->push_back(c);
        return *this;
    }

    // 003582f0
    basic_string(basic_string&& str) : _M_p(str._M_data())
    {
        str._M_data(_S_empty_rep()._M_refdata());
    }
    // 003584b0, w 0036a354
    basic_string& operator=(basic_string&& str)
    {
        this->swap(str);
        return *this;
    }
    // 003584c4, w 0036a368
    basic_string& assign(basic_string&& str)
    {
        this->swap(str);
        return *this;
    }
    // 00358310, 00358318
    const C* begin() const { return _M_data(); }
    const C* end() const { return _M_data() + this->size(); }
    // 00358348, 00358350
    const C* cbegin() const { return _M_data(); }
    const C* cend() const { return _M_data() + this->size(); }
    // 3583a0
    bool empty() const { return this->size() == 0; }
    // 003583b4
    const C& operator[](size_type pos) const { return _M_data()[pos]; }
    // 003583c0, w 0036a264
    const C& at(size_type n) const
    {
        if (n >= this->size())
            __throw_out_of_range("basic_string::at");
        return _M_data()[n];
    }
    // 003583ec, 003583f4, w 0036a298
    const C& front() const { return operator[](0); }
    const C& back() const { return operator[](this->size() - 1); }
    size_type copy(C* s, size_type n, size_type pos = 0) const;
    void swap(basic_string& s);
    A get_allocator() const { return A(); }
    size_type find(const C* s, size_type pos, size_type n) const;
    // 00358588, w 0036a430
    size_type find(const basic_string& str, size_type pos = 0) const { return this->find(str.data(), pos, str.size()); }
    // 00358594, w 0036a43c
    size_type find(const C* s, size_type pos = 0) const { return this->find(s, pos, T::length(s)); }
    size_type find(C c, size_type pos = 0) const;
    size_type rfind(const C* s, size_type pos, size_type n) const;
    // 00358658, w 0036a50c
    size_type rfind(const basic_string& str, size_type pos = npos) const
    {
        return this->rfind(str.data(), pos, str.size());
    }
    // 00358664, w 0036a518
    size_type rfind(const C* s, size_type pos = npos) const { return this->rfind(s, pos, T::length(s)); }
    size_type rfind(C c, size_type pos = npos) const;
    size_type find_first_of(const C* s, size_type pos, size_type n) const;
    // 00358734, w 0036a604
    size_type find_first_of(const basic_string& str, size_type pos = 0) const
    {
        return this->find_first_of(str.data(), pos, str.size());
    }
    // 00358740, w 0036a610
    size_type find_first_of(const C* s, size_type pos = 0) const { return this->find_first_of(s, pos, T::length(s)); }
    size_type find_first_of(C c, size_type pos = 0) const { return this->find(c, pos); }
    size_type find_last_of(const C* s, size_type pos, size_type n) const;
    size_type find_last_of(const basic_string& str, size_type pos = npos) const
    {
        return this->find_last_of(str.data(), pos, str.size());
    }
    size_type find_last_of(const C* s, size_type pos = npos) const { return this->find_last_of(s, pos, T::length(s)); }
    size_type find_last_of(C c, size_type pos = npos) const { return this->rfind(c, pos); }
    // w 0036a6f8
    size_type find_first_not_of(const C* s, size_type pos, size_type n) const;
    // w 0036a768
    size_type find_first_not_of(const basic_string& str, size_type pos = 0) const
    {
        return this->find_first_not_of(str.data(), pos, str.size());
    }
    // w 0036a774
    size_type find_first_not_of(const C* s, size_type pos = 0) const
    {
        return this->find_first_not_of(s, pos, T::length(s));
    }
    size_type find_first_not_of(C c, size_type pos = 0) const;
    size_type find_last_not_of(const C* s, size_type pos, size_type n) const;
    // 00358954, w 0036a85c
    size_type find_last_not_of(const basic_string& str, size_type pos = npos) const
    {
        return this->find_last_not_of(str.data(), pos, str.size());
    }
    // 00358960, w 0036a868
    size_type find_last_not_of(const C* s, size_type pos = npos) const
    {
        return this->find_last_not_of(s, pos, T::length(s));
    }
    size_type find_last_not_of(C c, size_type pos = npos) const;
    basic_string substr(size_type pos = 0, size_type n = npos) const
    {
        return basic_string(*this, _M_check(pos, "basic_string::substr"), n);
    }
    // 003589dc, w 0036a8e8
    int compare(const basic_string& str) const
    {
        const size_type size = this->size();
        const size_type osize = str.size();
        const size_type len = size < osize ? size : osize;
        int r = T::compare(_M_data(), str.data(), len);
        if (!r)
            r = _S_compare(size, osize);
        return r;
    }
    int compare(size_type pos, size_type n, const basic_string& str) const;
    int compare(size_type pos1, size_type n1, const basic_string& str, size_type pos2, size_type n2) const;
    int compare(const C* s) const;
    int compare(size_type pos, size_type n1, const C* s, size_type n2) const;
    size_type size() const { return _M_rep()->_M_length; }
    size_type length() const { return _M_rep()->_M_length; }
    size_type max_size() const { return _Rep::_S_max_size; }
    size_type capacity() const { return _M_rep()->_M_capacity; }
    // 003584d8, w 0036a37c
    const C* c_str() const { return _M_data(); }
    const C* data() const { return _M_data(); }

    C* begin();
    // 003597fc, w 0036b744
    reverse_iterator<C*> rend() { return reverse_iterator<C*>(this->begin()); }
    // 00359830, w 0036b778
    reverse_iterator<C*> rbegin() { return reverse_iterator<C*>(this->end()); }
    C* end();
    C& operator[](size_type pos);
    C& at(size_type pos);
    // 00359780, w 0036b69c
    C& front() { return operator[](0); }
    // 00359750, w 0036b66c
    C& back() { return operator[](this->size() - 1); }
    void resize(size_type n, C c);
    void resize(size_type n) { this->resize(n, C()); }

    void reserve(size_type res = 0);
    void push_back(C c);
    basic_string& assign(const basic_string& str);
    basic_string& assign(const basic_string& str, size_type pos, size_type n);
    basic_string& assign(const C* s, size_type n);
    // 003591c0, w 0036b0f0
    basic_string& assign(const C* s) { return this->assign(s, T::length(s)); }
    basic_string& assign(size_type n, C c) { return _M_replace_aux(size_type(0), this->size(), n, c); }
    basic_string& append(const basic_string& str);
    basic_string& append(const basic_string& str, size_type pos, size_type n);
    // 00359d0c, w 0036bc5c
    basic_string& append(std::initializer_list<C> l) { return this->append(l.begin(), l.size()); }
    basic_string& append(const C* s, size_type n);
    // 00359d24, w 0036bc74
    basic_string& append(const C* s) { return this->append(s, T::length(s)); }
    basic_string& append(size_type n, C c);
    // 003596a0, w 0036b5e8
    basic_string& insert(size_type pos1, const basic_string& str)
    {
        return this->insert(pos1, str, size_type(0), str.size());
    }
    // 00359634, w 0036b578
    basic_string& insert(size_type pos1, const basic_string& str, size_type pos2, size_type n)
    {
        return this->insert(pos1, str._M_data() + str._M_check(pos2, "basic_string::insert"), str._M_limit(pos2, n));
    }
    basic_string& insert(size_type pos, const C* s, size_type n);
    void insert(C* p, std::initializer_list<C> l) { this->insert(p - _M_ibegin(), l.begin(), l.size()); }
    // 00359308, w 0036b230
    basic_string& insert(size_type pos, size_type n, C c)
    {
        return _M_replace_aux(_M_check(pos, "basic_string::insert"), size_type(0), n, c);
    }
    // 0035937c, w 0036b2d4
    void insert(C* p, size_type n, C c) { this->replace(p, p, n, c); }
    basic_string& replace(size_type pos, size_type n1, const C* s, size_type n2);
    // 0035a860 (inside the block at 0035a818), w 0036c794
    basic_string& replace(size_type pos, size_type n, const basic_string& str)
    {
        return this->replace(pos, n, str._M_data(), str.size());
    }
    // 0035a818
    basic_string& replace(size_type pos1, size_type n1, const basic_string& str, size_type pos2, size_type n2)
    {
        return this->replace(pos1, n1, str._M_data() + str._M_check(pos2, "basic_string::replace"),
                             str._M_limit(pos2, n2));
    }
    // 0035a7d8, w 0036c754
    basic_string& replace(size_type pos, size_type n1, const C* s) { return this->replace(pos, n1, s, T::length(s)); }
    // 0035a8ec, w 0036c848
    basic_string& replace(C* i1, C* i2, const basic_string& str) { return this->replace(i1, i2, str._M_data(), str.size()); }
    // 0035a7bc (after the block at 0035a794)
    basic_string& replace(C* i1, C* i2, const C* s, size_type n) { return this->replace(i1 - _M_ibegin(), i2 - i1, s, n); }
    // 0035a8a8, w 0036c7fc
    basic_string& replace(C* i1, C* i2, const C* s) { return this->replace(i1, i2, s, T::length(s)); }
    // 0035a744
    basic_string& replace(C* i1, C* i2, C* k1, C* k2) { return this->replace(i1 - _M_ibegin(), i2 - i1, k1, k2 - k1); }
    // 0035a76c
    // w 0036c87c (by order: one of the four k1, k2 twins)
    basic_string& replace(C* i1, C* i2, const C* k1, const C* k2)
    {
        return this->replace(i1 - _M_ibegin(), i2 - i1, k1, k2 - k1);
    }
    // 0035a794
    basic_string& replace(C* i1, C* i2, __normal_iterator<C*> k1, __normal_iterator<C*> k2)
    {
        return this->replace(i1 - _M_ibegin(), i2 - i1, k1.base(), k2 - k1);
    }
    // 0035a794 twin for const_iterator: see notes
    basic_string& replace(C* i1, C* i2, __normal_iterator<const C*> k1, __normal_iterator<const C*> k2)
    {
        return this->replace(i1 - _M_ibegin(), i2 - i1, k1.base(), k2 - k1);
    }
    // 0035a880
    basic_string& replace(C* i1, C* i2, std::initializer_list<C> l)
    {
        return this->replace(i1 - _M_ibegin(), i2 - i1, l.begin(), l.size());
    }
    // 00359288, w 0036b1ac
    basic_string& replace(size_type pos, size_type n1, size_type n2, C c)
    {
        return _M_replace_aux(_M_check(pos, "basic_string::replace"), _M_limit(pos, n1), n2, c);
    }
    basic_string& replace(C* i1, C* i2, size_type n, C c)
    {
        return _M_replace_aux(i1 - _M_ibegin(), i2 - i1, n, c);
    }
    // 0035944c, w 0036b384
    basic_string& erase(size_type pos = 0, size_type n = npos)
    {
        _M_mutate(_M_check(pos, "basic_string::erase"), _M_limit(pos, n), size_type(0));
        return *this;
    }
    C* erase(C* position);
    int compare(size_type pos, size_type n1, const C* s) const;

    basic_string& _M_replace_aux(size_type pos1, size_type n1, size_type n2, C c);
    basic_string& _M_replace_safe(size_type pos1, size_type n1, const C* s, size_type n2);
};

template <class C, class T, class A> const C basic_string<C, T, A>::_Rep::_S_terminal = C();

// the empty rep, 0x00454090 for char: length, capacity, refcount, then the terminator.
template <class C, class T, class A>
size_t basic_string<C, T, A>::_Rep::_S_empty_rep_storage[(sizeof(_Rep_base) + sizeof(C) + sizeof(size_t) - 1) /
                                                          sizeof(size_t)];

template <class C, class T, class A>
basic_string<C, T, A> operator+(const C* lhs, const basic_string<C, T, A>& rhs);

typedef basic_string<char> string;
typedef basic_string<wchar_t> wstring;

} // namespace zamf_rt
