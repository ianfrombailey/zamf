// gnustl ostream.tcc, ostream_insert.h, ostream (inline free functions), instantiated for char and wchar_t
// (ostream-inst.cc, wostream-inst.cc). Each comment has the char address and the wchar_t one.
#include "rt_eh.h"
#include "rt_streams.h"

namespace zamf_rt {

using __cxxabiv1::__forced_unwind;

// 00353874; w 0035594c
template <class C> basic_ostream<C>::sentry::sentry(basic_ostream& os) : _M_ok(false), _M_os(os)
{
    if (os.tie() && os.good())
        os.tie()->flush();
    if (os.good())
        _M_ok = true;
    else
        os.setstate(ios_base::failbit);
}

// 003533d4; w 003554ac
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(basic_ostream& (*pf)(basic_ostream&))
{
    return pf(*this);
}

// 003533e0; w 003554b8
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(__ios_type& (*pf)(__ios_type&))
{
    pf(*this);
    return *this;
}

// 00353400; w 003554d8
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(ios_base& (*pf)(ios_base&))
{
    pf(*this);
    return *this;
}

// 00354454 long, 0035466c unsigned long, 00354858 bool, 00354a3c long long, 00354c28 unsigned long long,
// 00354e14 double, 00355024 long double, 00355210 const void*; w from 00356784 unsigned long on, same order
template <class C> template <class V> basic_ostream<C>& basic_ostream<C>::_M_insert(V v)
{
    sentry cerb(*this);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const __num_put_type& np = __check_facet(this->_M_num_put);
            if (np.put(ostreambuf_iterator<C>(this->rdbuf()), *this, this->fill(), v).failed())
                err |= ios_base::badbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
        if (err)
            this->setstate(err);
    }
    return *this;
}

// not counted
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(short n)
{
    const ios_base::fmtflags fmt = this->flags() & ios_base::basefield;
    if (fmt == ios_base::oct || fmt == ios_base::hex)
        return _M_insert(static_cast<long>(static_cast<unsigned short>(n)));
    else
        return _M_insert(static_cast<long>(n));
}

// not counted
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(int n)
{
    const ios_base::fmtflags fmt = this->flags() & ios_base::basefield;
    if (fmt == ios_base::oct || fmt == ios_base::hex)
        return _M_insert(static_cast<long>(static_cast<unsigned int>(n)));
    else
        return _M_insert(static_cast<long>(n));
}

// 00353c18 (+ landing pads 00353d0c, 00353d68, 00353d70); w 00355cf4 (+ 00355de8, 00355e44, 00355e4c)
template <class C> basic_ostream<C>& basic_ostream<C>::operator<<(__streambuf_type* sbin)
{
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this);
    if (cerb && sbin) {
        try {
            if (!__copy_streambufs(sbin, this->rdbuf()))
                err |= ios_base::failbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::failbit);
        }
    } else if (!sbin)
        err |= ios_base::badbit;
    if (err)
        this->setstate(err);
    return *this;
}

// 00353ab4 (+ landing pad 00353bb4); w 00355b8c (+ 00355c90, 00355cec)
template <class C> basic_ostream<C>& basic_ostream<C>::put(char_type c)
{
    sentry cerb(*this);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type put = this->rdbuf()->sputc(c);
            if (put == __streambuf_type::eof())
                err |= ios_base::badbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
        if (err)
            this->setstate(err);
    }
    return *this;
}

// 0035396c (+ landing pads 00353a50, 00353aac); w 00355a44 (+ 00355b28, 00355b84)
template <class C> basic_ostream<C>& basic_ostream<C>::write(const char_type* s, streamsize n)
{
    sentry cerb(*this);
    if (cerb) {
        try {
            _M_write(s, n);
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    return *this;
}

// 0035346c (+ landing pad 003534c0); w 00355544 (+ 00355598)
template <class C> basic_ostream<C>& basic_ostream<C>::flush()
{
    ios_base::iostate err = ios_base::goodbit;
    try {
        if (this->rdbuf() && this->rdbuf()->pubsync() == -1)
            err |= ios_base::badbit;
    } catch (__forced_unwind&) {
        this->_M_setstate(ios_base::badbit);
        throw;
    } catch (...) {
        this->_M_setstate(ios_base::badbit);
    }
    if (err)
        this->setstate(err);
    return *this;
}

// 0035351c (+ landing pad 00353598); w 003555f4 (+ 00355670)
template <class C> streampos basic_ostream<C>::tellp()
{
    pos_type ret = pos_type(-1);
    try {
        if (!this->fail())
            ret = this->rdbuf()->pubseekoff(0, ios_base::cur, ios_base::out);
    } catch (__forced_unwind&) {
        this->_M_setstate(ios_base::badbit);
        throw;
    } catch (...) {
        this->_M_setstate(ios_base::badbit);
    }
    return ret;
}

// 003535f4 (+ landing pad 003536a4); w 003556cc (+ 0035577c)
template <class C> basic_ostream<C>& basic_ostream<C>::seekp(pos_type pos)
{
    ios_base::iostate err = ios_base::goodbit;
    try {
        if (!this->fail()) {
            const pos_type p = this->rdbuf()->pubseekpos(pos, ios_base::out);
            if (streamoff(p) == streamoff(-1))
                err |= ios_base::failbit;
        }
    } catch (__forced_unwind&) {
        this->_M_setstate(ios_base::badbit);
        throw;
    } catch (...) {
        this->_M_setstate(ios_base::badbit);
    }
    if (err)
        this->setstate(err);
    return *this;
}

// 00353700; w 003557d8
template <class C> basic_ostream<C>& basic_ostream<C>::seekp(off_type off, ios_base::seekdir dir)
{
    ios_base::iostate err = ios_base::goodbit;
    try {
        if (!this->fail()) {
            const pos_type p = this->rdbuf()->pubseekoff(off, dir, ios_base::out);
            if (streamoff(p) == streamoff(-1))
                err |= ios_base::failbit;
        }
    } catch (__forced_unwind&) {
        this->_M_setstate(ios_base::badbit);
        throw;
    } catch (...) {
        this->_M_setstate(ios_base::badbit);
    }
    if (err)
        this->setstate(err);
    return *this;
}

// ostream_insert.h
template <class C> static inline void __ostream_write(basic_ostream<C>& out, const C* s, streamsize n)
{
    const streamsize put = out.rdbuf()->sputn(s, n);
    if (put != n)
        out.setstate(ios_base::badbit);
}

template <class C> static inline void __ostream_fill(basic_ostream<C>& out, streamsize n)
{
    const C c = out.fill();
    for (; n > 0; --n) {
        const int put = out.rdbuf()->sputc(c);
        if (put == basic_streambuf<C>::eof()) {
            out.setstate(ios_base::badbit);
            break;
        }
    }
}

// 00353f10 (+ landing pad 003542a8); w 00355fb4
template <class C> basic_ostream<C>& __ostream_insert(basic_ostream<C>& out, const C* s, streamsize n)
{
    typename basic_ostream<C>::sentry cerb(out);
    if (cerb) {
        try {
            const streamsize w = out.width();
            if (w > n) {
                const bool left = ((out.flags() & ios_base::adjustfield) == ios_base::left);
                if (!left)
                    __ostream_fill(out, w - n);
                if (out.good())
                    __ostream_write(out, s, n);
                if (left && out.good())
                    __ostream_fill(out, w - n);
            } else
                __ostream_write(out, s, n);
            out.width(0);
        } catch (__forced_unwind&) {
            out._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            out._M_setstate(ios_base::badbit);
        }
    }
    return out;
}

// 00354348; w 003563c0
template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& out, C c)
{
    return __ostream_insert(out, &c, 1);
}

basic_ostream<wchar_t>& operator<<(basic_ostream<wchar_t>& out, char c)
{
    return (out << out.widen(c));
}

// 0035436c
basic_ostream<char>& operator<<(basic_ostream<char>& out, signed char c)
{
    return (out << static_cast<char>(c));
}

// 00354390
basic_ostream<char>& operator<<(basic_ostream<char>& out, unsigned char c)
{
    return (out << static_cast<char>(c));
}

// 003542f8 (not counted); w 00356370
template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& out, const C* s)
{
    if (!s)
        out.setstate(ios_base::badbit);
    else
        __ostream_insert(out, s, static_cast<streamsize>(char_traits<C>::length(s)));
    return out;
}

// 003543b4
basic_ostream<char>& operator<<(basic_ostream<char>& out, const signed char* s)
{
    return (out << reinterpret_cast<const char*>(s));
}

// 00354404
basic_ostream<char>& operator<<(basic_ostream<char>& out, const unsigned char* s)
{
    return (out << reinterpret_cast<const char*>(s));
}

// w 003563e4
basic_ostream<wchar_t>& operator<<(basic_ostream<wchar_t>& out, const char* s)
{
    if (!s)
        out.setstate(ios_base::badbit);
    else {
        const size_t clen = char_traits<char>::length(s);
        try {
            struct __ptr_guard {
                wchar_t* p;
                __ptr_guard(wchar_t* ip) : p(ip) {}
                ~__ptr_guard() { delete[] p; }
                wchar_t* get() { return p; }
            } pg(new wchar_t[clen]);
            wchar_t* ws = pg.get();
            for (size_t i = 0; i < clen; ++i)
                ws[i] = out.widen(s[i]);
            __ostream_insert(out, ws, clen);
        } catch (__forced_unwind&) {
            out._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            out._M_setstate(ios_base::badbit);
        }
    }
    return out;
}

// 00353d78; w 00355e58
template <class C> basic_ostream<C>& endl(basic_ostream<C>& os)
{
    return flush(os.put(os.widen('\n')));
}

template <class C> basic_ostream<C>& ends(basic_ostream<C>& os)
{
    return os.put(C());
}

template <class C> basic_ostream<C>& flush(basic_ostream<C>& os)
{
    return os.flush();
}

template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& os, const basic_string<C>& str)
{
    return __ostream_insert(os, str.data(), str.size());
}

#define RT_OSTREAM_INST(C)                                                                                              \
    template class basic_ostream<C>;                                                                                   \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(long);                                                      \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(unsigned long);                                             \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(bool);                                                      \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(long long);                                                 \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(unsigned long long);                                        \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(double);                                                    \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(long double);                                               \
    template basic_ostream<C>& basic_ostream<C>::_M_insert(const void*);                                               \
    template basic_ostream<C>& __ostream_insert(basic_ostream<C>&, const C*, streamsize);                              \
    template basic_ostream<C>& operator<<(basic_ostream<C>&, C);                                                       \
    template basic_ostream<C>& operator<<(basic_ostream<C>&, const C*);                                                \
    template basic_ostream<C>& endl(basic_ostream<C>&);                                                                \
    template basic_ostream<C>& ends(basic_ostream<C>&);                                                                \
    template basic_ostream<C>& flush(basic_ostream<C>&);                                                               \
    template basic_ostream<C>& operator<<(basic_ostream<C>&, const basic_string<C>&);                                  \
    template class basic_iostream<C>;

RT_OSTREAM_INST(char)
RT_OSTREAM_INST(wchar_t)

} // namespace zamf_rt
