// gnustl string-inst.cc: basic_string<char> members (bits/basic_string.tcc).
#include "rt_string.h"

namespace zamf_rt {

// 00358c70, w 0036ab88
template <class C, class T, class A>
typename basic_string<C, T, A>::_Rep* basic_string<C, T, A>::_Rep::_S_create(size_type capacity,
                                                                              size_type oldCapacity, const A& a)
{
    if (capacity > _S_max_size)
        __throw_length_error("basic_string::_S_create");

    const size_type pagesize = 4096;
    const size_type malloc_header_size = 4 * sizeof(void*);

    // grow at least exponentially
    if (capacity > oldCapacity && capacity < 2 * oldCapacity)
        capacity = 2 * oldCapacity;

    size_type size = (capacity + 1) * sizeof(C) + sizeof(_Rep);
    const size_type adj_size = size + malloc_header_size;
    if (adj_size > pagesize && capacity > oldCapacity) {
        // round big strings up to whole pages
        const size_type extra = pagesize - adj_size % pagesize;
        capacity += extra / sizeof(C);
        if (capacity > _S_max_size)
            capacity = _S_max_size;
        size = (capacity + 1) * sizeof(C) + sizeof(_Rep);
    }

    void* place = ::operator new(size);
    _Rep* p = new (place) _Rep;
    p->_M_capacity = capacity;
    p->_M_set_sharable();
    return p;
}

// gcc's partial inlining split of _M_dispose: the refcount drop and the free.
// 00358dc4, w 0036acec
template <class C, class T, class A> void basic_string<C, T, A>::_Rep::_M_dispose_part(const A& a)
{
    if (__sync_fetch_and_add_4(&this->_M_refcount, -1) <= 0)
        _M_destroy(a);
}

// 003598e8, w 0036b830
template <class C, class T, class A> C* basic_string<C, T, A>::_Rep::_M_clone(const A& a, size_type res)
{
    const size_type requested = this->_M_length + res;
    _Rep* r = _Rep::_S_create(requested, this->_M_capacity, a);
    if (this->_M_length)
        _M_copy(r->_M_refdata(), _M_refdata(), this->_M_length);
    r->_M_set_length_and_sharable(this->_M_length);
    return r->_M_refdata();
}

// 00358cf4, w 0036ac1c
template <class C, class T, class A>
C* basic_string<C, T, A>::_S_construct(size_type n, C c, const A& a)
{
    if (n == 0)
        return _S_empty_rep()._M_refdata();
    _Rep* r = _Rep::_S_create(n, size_type(0), a);
    if (n)
        _M_assign(r->_M_refdata(), n, c);
    r->_M_set_length_and_sharable(n);
    return r->_M_refdata();
}

// forward iterator version.
template <class C, class T, class A>
template <class It>
// 0035a180, 0035a230, 0035a40c; w 0036c0cc, 0036c180, 0036c360
C* basic_string<C, T, A>::_S_construct(It beg, It end, const A& a)
{
    if (beg == end)
        return _S_empty_rep()._M_refdata();
    if (__is_null_pointer(beg))
        __throw_logic_error("basic_string::_S_construct null not valid");
    const size_type dnew = (size_type)(end - beg);
    _Rep* r = _Rep::_S_create(dnew, size_type(0), a);
    _M_copy(r->_M_refdata(), __iter_ptr(beg), dnew);
    r->_M_set_length_and_sharable(dnew);
    return r->_M_refdata();
}

// 00358d9c, w 0036acc4
template <class C, class T, class A> basic_string<C, T, A>::basic_string(const A& a) :
    _M_p(_S_construct(size_type(), C(), a))
{
}

// 00359f60, w 0036beac
template <class C, class T, class A> basic_string<C, T, A>::basic_string(const basic_string& str) :
    _M_p(str._M_rep()->_M_grab(A(), A()))
{
}

// 0035a378, w 0036c2cc
template <class C, class T, class A>
basic_string<C, T, A>::basic_string(const basic_string& str, size_type pos, size_type n) :
    _M_p(_S_construct(str._M_data() + str._M_check(pos, "basic_string::basic_string"),
                      str._M_data() + str._M_limit(pos, n) + pos, A()))
{
}

// 0035a320, w 0036c274
template <class C, class T, class A>
basic_string<C, T, A>::basic_string(const basic_string& str, size_type pos, size_type n, const A& a) :
    _M_p(_S_construct(str._M_data() + str._M_check(pos, "basic_string::basic_string"),
                      str._M_data() + str._M_limit(pos, n) + pos, a))
{
}

template <class C, class T, class A> basic_string<C, T, A>::basic_string(const C* s, size_type n, const A& a) :
    _M_p(_S_construct(s, s + n, a))
{
}

// 0035a538, w 0036c490
template <class C, class T, class A> basic_string<C, T, A>::basic_string(const C* s, const A& a) :
    _M_p(_S_construct(s, s ? s + T::length(s) : s + npos, a))
{
}

// 00358d78, w 0036aca0
template <class C, class T, class A> basic_string<C, T, A>::basic_string(size_type n, C c, const A& a) :
    _M_p(_S_construct(n, c, a))
{
}

// 003596c0, w 0036b608
template <class C, class T, class A> void basic_string<C, T, A>::_M_leak_hard()
{
    if (_M_rep() == &_S_empty_rep())
        return;
    if (_M_rep()->_M_is_shared())
        _M_mutate(0, 0, 0);
    _M_rep()->_M_set_leaked();
}

// 00358e4c, w 0036ad74
template <class C, class T, class A>
void basic_string<C, T, A>::_M_mutate(size_type pos, size_type len1, size_type len2)
{
    const size_type old_size = this->size();
    const size_type new_size = old_size + len2 - len1;
    const size_type how_much = old_size - pos - len1;

    if (new_size > this->capacity() || _M_rep()->_M_is_shared()) {
        // must reallocate
        const A a = A();
        _Rep* r = _Rep::_S_create(new_size, this->capacity(), a);
        if (pos)
            _M_copy(r->_M_refdata(), _M_data(), pos);
        if (how_much)
            _M_copy(r->_M_refdata() + pos + len2, _M_data() + pos + len1, how_much);
        _M_rep()->_M_dispose(a);
        _M_data(r->_M_refdata());
    } else if (how_much && len1 != len2) {
        // work in place
        _M_move(_M_data() + pos + len2, _M_data() + pos + len1, how_much);
    }
    _M_rep()->_M_set_length_and_sharable(new_size);
}

// 003599c8, w 0036b910
template <class C, class T, class A> void basic_string<C, T, A>::reserve(size_type res)
{
    if (res != this->capacity() || _M_rep()->_M_is_shared()) {
        // make sure we don't shrink below the current size
        if (res < this->size())
            res = this->size();
        const A a = A();
        C* tmp = _M_rep()->_M_clone(a, res - this->size());
        _M_rep()->_M_dispose(a);
        _M_data(tmp);
    }
}

template <class C, class T, class A> void basic_string<C, T, A>::push_back(C c)
{
    const size_type len = 1 + this->size();
    if (len > this->capacity() || _M_rep()->_M_is_shared())
        this->reserve(len);
    T::assign(_M_data()[this->size()], c);
    _M_rep()->_M_set_length_and_sharable(len);
}

// 003597d4, w 0036b71c
template <class C, class T, class A> C* basic_string<C, T, A>::begin()
{
    _M_leak();
    return _M_data();
}

// 003597a8, w 0036b6f0
template <class C, class T, class A> C* basic_string<C, T, A>::end()
{
    _M_leak();
    return _M_data() + this->size();
}

// 00359724, w 0036b6c4
template <class C, class T, class A> C& basic_string<C, T, A>::operator[](size_type pos)
{
    _M_leak();
    return _M_data()[pos];
}

// 0035986c, w 0036b7b4
template <class C, class T, class A> C& basic_string<C, T, A>::at(size_type pos)
{
    if (pos >= size())
        __throw_out_of_range("basic_string::at");
    _M_leak();
    return _M_data()[pos];
}

// 00359fc8, w 0036bf14
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::assign(const basic_string& str)
{
    if (_M_rep() != str._M_rep()) {
        const A a = A();
        C* tmp = str._M_rep()->_M_grab(a, a);
        _M_rep()->_M_dispose(a);
        _M_data(tmp);
    }
    return *this;
}

// 00359158, w 0036b088
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::assign(const basic_string& str, size_type pos, size_type n)
{
    return this->assign(str._M_data() + str._M_check(pos, "basic_string::assign"), str._M_limit(pos, n));
}

// 00359024, w 0036af54
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::assign(const C* s, size_type n)
{
    _M_check_length(this->size(), n, "basic_string::assign");
    if (_M_disjunct(s) || _M_rep()->_M_is_shared())
        return _M_replace_safe(size_type(0), this->size(), s, n);
    // work in place
    const size_type pos = s - _M_data();
    if (pos >= n)
        _M_copy(_M_data(), s, n);
    else if (pos)
        _M_move(_M_data(), s, n);
    _M_rep()->_M_set_length_and_sharable(n);
    return *this;
}

// 00359abc, w 0036ba00
template <class C, class T, class A> basic_string<C, T, A>& basic_string<C, T, A>::append(size_type n, C c)
{
    if (n) {
        _M_check_length(size_type(0), n, "basic_string::append");
        const size_type len = n + this->size();
        if (len > this->capacity() || _M_rep()->_M_is_shared())
            this->reserve(len);
        _M_assign(_M_data() + this->size(), n, c);
        _M_rep()->_M_set_length_and_sharable(len);
    }
    return *this;
}

// 00359bd8, w 0036bb1c
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::append(const C* s, size_type n)
{
    if (n) {
        _M_check_length(size_type(0), n, "basic_string::append");
        const size_type len = n + this->size();
        if (len > this->capacity() || _M_rep()->_M_is_shared()) {
            if (_M_disjunct(s)) {
                this->reserve(len);
            } else {
                const size_type off = s - _M_data();
                this->reserve(len);
                s = _M_data() + off;
            }
        }
        _M_copy(_M_data() + this->size(), s, n);
        _M_rep()->_M_set_length_and_sharable(len);
    }
    return *this;
}

// 00359418, w 0036b34c
template <class C, class T, class A> C* basic_string<C, T, A>::erase(C* position)
{
    const size_type pos = position - _M_ibegin();
    _M_mutate(pos, size_type(1), size_type(0));
    _M_rep()->_M_set_leaked();
    return _M_data() + pos;
}

// 00358b30, w 0036aa40
template <class C, class T, class A>
int basic_string<C, T, A>::compare(size_type pos, size_type n1, const C* s) const
{
    _M_check(pos, "basic_string::compare");
    n1 = _M_limit(pos, n1);
    const size_type osize = T::length(s);
    const size_type len = n1 < osize ? n1 : osize;
    int r = T::compare(_M_data() + pos, s, len);
    if (!r)
        r = (int)(n1 - osize);
    return r;
}

// 003591e8, w 0036b118
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::_M_replace_aux(size_type pos1, size_type n1, size_type n2, C c)
{
    _M_check_length(n1, n2, "basic_string::_M_replace_aux");
    _M_mutate(pos1, n1, n2);
    if (n2)
        _M_assign(_M_data() + pos1, n2, c);
    return *this;
}

// 00358fc4, w 0036aef4
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::_M_replace_safe(size_type pos1, size_type n1, const C* s,
                                                              size_type n2)
{
    _M_mutate(pos1, n1, n2);
    if (n2)
        _M_copy(_M_data() + pos1, s, n2);
    return *this;
}

// 0035a078, w 0036bfc4
template <class C, class T, class A>
basic_string<C, T, A> operator+(const C* lhs, const basic_string<C, T, A>& rhs)
{
    typedef basic_string<C, T, A> S;
    typedef typename S::size_type size_type;
    const size_type len = T::length(lhs);
    S str;
    str.reserve(len + rhs.size());
    str.append(lhs, len);
    str.append(rhs._M_data(), rhs.size());
    return str;
}

// 0035944c (erase(pos, n) is the head of this block; insert(pos, s, n) starts at 00359490)
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::insert(size_type pos, const C* s, size_type n)
{
    _M_check(pos, "basic_string::insert");
    _M_check_length(size_type(0), n, "basic_string::insert");
    if (_M_disjunct(s) || _M_rep()->_M_is_shared())
        return _M_replace_safe(pos, size_type(0), s, n);
    // s points into our own buffer: work in place.
    const size_type off = s - _M_data();
    _M_mutate(pos, 0, n);
    s = _M_data() + off;
    C* p = _M_data() + pos;
    if (s + n <= p)
        _M_copy(p, s, n);
    else if (s >= p)
        _M_copy(p, s + n, n);
    else {
        const size_type nleft = p - s;
        _M_copy(p, s, nleft);
        _M_copy(p + nleft, p + n, n - nleft);
    }
    return *this;
}

// 00359b84, w 0036bac8
template <class C, class T, class A> void basic_string<C, T, A>::resize(size_type n, C c)
{
    const size_type size = this->size();
    _M_check_length(size, n, "basic_string::resize");
    if (size < n)
        this->append(n - size, c);
    else if (n < size)
        this->_M_mutate(n, size - n, size_type(0));
}

// 00359e20, w 0036bd70
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::append(const basic_string& str)
{
    const size_type size = str.size();
    if (size) {
        const size_type len = size + this->size();
        if (len > this->capacity() || _M_rep()->_M_is_shared())
            this->reserve(len);
        _M_copy(_M_data() + this->size(), str._M_data(), size);
        _M_rep()->_M_set_length_and_sharable(len);
    }
    return *this;
}

// 00359d4c, w 0036bc9c
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::append(const basic_string& str, size_type pos, size_type n)
{
    str._M_check(pos, "basic_string::append");
    n = str._M_limit(pos, n);
    if (n) {
        const size_type len = n + this->size();
        if (len > this->capacity() || _M_rep()->_M_is_shared())
            this->reserve(len);
        _M_copy(_M_data() + this->size(), str._M_data() + pos, n);
        _M_rep()->_M_set_length_and_sharable(len);
    }
    return *this;
}

// 0035a5a0, w 0036c4f8
template <class C, class T, class A>
basic_string<C, T, A>& basic_string<C, T, A>::replace(size_type pos, size_type n1, const C* s, size_type n2)
{
    _M_check(pos, "basic_string::replace");
    n1 = _M_limit(pos, n1);
    _M_check_length(n1, n2, "basic_string::replace");
    bool left;
    if (_M_disjunct(s) || _M_rep()->_M_is_shared())
        return _M_replace_safe(pos, n1, s, n2);
    else if ((left = s + n2 <= _M_data() + pos) || _M_data() + pos + n1 <= s) {
        // work in place: s does not overlap the replaced part.
        size_type off = s - _M_data();
        if (!left)
            off += n2 - n1;
        _M_mutate(pos, n1, n2);
        _M_copy(_M_data() + pos, _M_data() + off, n2);
        return *this;
    } else {
        // overlaps: copy it first.
        const basic_string tmp(s, n2);
        return _M_replace_safe(pos, n1, tmp._M_data(), n2);
    }
}

// 00358408, w 0036a2ac
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::copy(C* s, size_type n, size_type pos) const
{
    _M_check(pos, "basic_string::copy");
    n = _M_limit(pos, n);
    if (n)
        _M_copy(s, _M_data() + pos, n);
    // no terminating null
    return n;
}

// 0035847c, w 0036a320
template <class C, class T, class A> void basic_string<C, T, A>::swap(basic_string& s)
{
    if (_M_rep()->_M_is_leaked())
        _M_rep()->_M_set_sharable();
    if (s._M_rep()->_M_is_leaked())
        s._M_rep()->_M_set_sharable();
    C* tmp = _M_data();
    _M_data(s._M_data());
    s._M_data(tmp);
}

// 003584e4, w 0036a388
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find(const C* s, size_type pos,
                                                                     size_type n) const
{
    const size_type size = this->size();
    const C* data = _M_data();
    if (n == 0)
        return pos <= size ? pos : npos;
    if (n <= size) {
        for (; pos <= size - n; ++pos)
            if (T::eq(data[pos], s[0]) && T::compare(data + pos + 1, s + 1, n - 1) == 0)
                return pos;
    }
    return npos;
}

// 003585c4, w 0036a46c
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find(C c, size_type pos) const
{
    size_type ret = npos;
    const size_type size = this->size();
    if (pos < size) {
        const C* data = _M_data();
        const size_type n = size - pos;
        const C* p = T::find(data + pos, n, c);
        if (p)
            ret = p - data;
    }
    return ret;
}

// 003585f8, w 0036a4a4
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::rfind(const C* s, size_type pos,
                                                                      size_type n) const
{
    const size_type size = this->size();
    if (n <= size) {
        pos = pos < size - n ? pos : size - n;
        const C* data = _M_data();
        do {
            if (T::compare(data + pos, s, n) == 0)
                return pos;
        } while (pos-- > 0);
    }
    return npos;
}

// 00358694, w 0036a548
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::rfind(C c, size_type pos) const
{
    size_type size = this->size();
    if (size) {
        if (--size > pos)
            size = pos;
        for (++size; size-- > 0;)
            if (T::eq(_M_data()[size], c))
                return size;
    }
    return npos;
}

// 003586e0, w 0036a598
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_first_of(const C* s, size_type pos,
                                                                              size_type n) const
{
    for (; n && pos < this->size(); ++pos) {
        const C* p = T::find(s, n, _M_data()[pos]);
        if (p)
            return pos;
    }
    return npos;
}

template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_last_of(const C* s, size_type pos,
                                                                             size_type n) const
{
    size_type size = this->size();
    if (size && n) {
        if (--size > pos)
            size = pos;
        do {
            if (T::find(s, n, _M_data()[size]))
                return size;
        } while (size-- != 0);
    }
    return npos;
}

template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_first_not_of(const C* s, size_type pos,
                                                                                  size_type n) const
{
    for (; pos < this->size(); ++pos)
        if (!T::find(s, n, _M_data()[pos]))
            return pos;
    return npos;
}

// 003588b0, w 0036a7a4
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_first_not_of(C c, size_type pos) const
{
    for (; pos < this->size(); ++pos)
        if (!T::eq(_M_data()[pos], c))
            return pos;
    return npos;
}

// 003588f4, w 0036a7ec
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_last_not_of(const C* s, size_type pos,
                                                                                 size_type n) const
{
    size_type size = this->size();
    if (size) {
        if (--size > pos)
            size = pos;
        do {
            if (!T::find(s, n, _M_data()[size]))
                return size;
        } while (size--);
    }
    return npos;
}

// 00358990, w 0036a898
template <class C, class T, class A>
typename basic_string<C, T, A>::size_type basic_string<C, T, A>::find_last_not_of(C c, size_type pos) const
{
    size_type size = this->size();
    if (size) {
        if (--size > pos)
            size = pos;
        do {
            if (!T::eq(_M_data()[size], c))
                return size;
        } while (size--);
    }
    return npos;
}

// 00358a0c, w 0036a918
template <class C, class T, class A>
int basic_string<C, T, A>::compare(size_type pos, size_type n, const basic_string& str) const
{
    _M_check(pos, "basic_string::compare");
    n = _M_limit(pos, n);
    const size_type osize = str.size();
    const size_type len = n < osize ? n : osize;
    int r = T::compare(_M_data() + pos, str.data(), len);
    if (!r)
        r = _S_compare(n, osize);
    return r;
}

// 00358a64 (inside the block at 00358a0c)
template <class C, class T, class A>
int basic_string<C, T, A>::compare(size_type pos1, size_type n1, const basic_string& str, size_type pos2,
                                   size_type n2) const
{
    _M_check(pos1, "basic_string::compare");
    str._M_check(pos2, "basic_string::compare");
    n1 = _M_limit(pos1, n1);
    n2 = str._M_limit(pos2, n2);
    const size_type len = n1 < n2 ? n1 : n2;
    int r = T::compare(_M_data() + pos1, str.data() + pos2, len);
    if (!r)
        r = _S_compare(n1, n2);
    return r;
}

// 00358af0
template <class C, class T, class A> int basic_string<C, T, A>::compare(const C* s) const
{
    const size_type size = this->size();
    const size_type osize = T::length(s);
    const size_type len = size < osize ? size : osize;
    int r = T::compare(_M_data(), s, len);
    if (!r)
        r = _S_compare(size, osize);
    return r;
}

template <class C, class T, class A>
int basic_string<C, T, A>::compare(size_type pos, size_type n1, const C* s, size_type n2) const
{
    _M_check(pos, "basic_string::compare");
    n1 = _M_limit(pos, n1);
    const size_type len = n1 < n2 ? n1 : n2;
    int r = T::compare(_M_data() + pos, s, len);
    if (!r)
        r = _S_compare(n1, n2);
    return r;
}

template class basic_string<char>;
template char* basic_string<char>::_S_construct<const char*>(const char*, const char*, const allocator<char>&);
template char* basic_string<char>::_S_construct<char*>(char*, char*, const allocator<char>&);
template string operator+(const char*, const string&);
// 0035a180 _S_construct, 0035a208 the constructor, w 0036c0cc, w 0036c158
template basic_string<char>::basic_string(__normal_iterator<char*>, __normal_iterator<char*>, const allocator<char>&);
template basic_string<char>::basic_string(char*, char*, const allocator<char>&);
// 0035a91c, 0035a934, w 0036c8b8
template bool operator==(const __normal_iterator<char*>&, const __normal_iterator<char*>&);
template bool operator==(const __normal_iterator<const char*>&, const __normal_iterator<const char*>&);
template basic_string<char>::basic_string(const char*, const char*, const allocator<char>&);

// wstring-inst.cc: the same members for wchar_t (0036a008..0036c8d0, w addresses next to the char ones).
template class basic_string<wchar_t>;
template wchar_t* basic_string<wchar_t>::_S_construct<const wchar_t*>(const wchar_t*, const wchar_t*,
                                                                      const allocator<wchar_t>&);
template wchar_t* basic_string<wchar_t>::_S_construct<wchar_t*>(wchar_t*, wchar_t*, const allocator<wchar_t>&);
template wstring operator+(const wchar_t*, const wstring&);
template basic_string<wchar_t>::basic_string(__normal_iterator<wchar_t*>, __normal_iterator<wchar_t*>,
                                             const allocator<wchar_t>&);
template basic_string<wchar_t>::basic_string(wchar_t*, wchar_t*, const allocator<wchar_t>&);
template basic_string<wchar_t>::basic_string(const wchar_t*, const wchar_t*, const allocator<wchar_t>&);
// 0036c8b8
template bool operator==(const __normal_iterator<wchar_t*>&, const __normal_iterator<wchar_t*>&);

} // namespace zamf_rt
