// gnustl istream.tcc, istream (inline members) and basic_string.tcc extractors, instantiated for char and
// wchar_t (istream-inst.cc, wistream-inst.cc). The istream.cc specializations are in istream_spec.cpp.
// Each comment has the char address and the wchar_t one.
#include "rt_eh.h"
#include "rt_streams.h"

#include <limits.h>

namespace zamf_rt {

using __cxxabiv1::__forced_unwind;

// 0033deec; w 0034082c
template <class C> basic_istream<C>::sentry::sentry(basic_istream& in, bool noskip) : _M_ok(false)
{
    ios_base::iostate err = ios_base::goodbit;
    if (in.good()) {
        if (in.tie())
            in.tie()->flush();
        if (!noskip && (in.flags() & ios_base::skipws)) {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = in.rdbuf();
            int_type c = sb->sgetc();

            const __ctype_type& ct = __check_facet(in._M_ctype);
            while (c != eof && ct.is(ctype_base::space, char_type(c)))
                c = sb->snextc();

            if (c == eof)
                err |= ios_base::eofbit;
        }
    }

    if (in.good() && err == ios_base::goodbit)
        _M_ok = true;
    else {
        err |= ios_base::failbit;
        in.setstate(err);
    }
}

// 0033dd78; w 003406dc
template <class C> basic_istream<C>& basic_istream<C>::operator>>(basic_istream& (*pf)(basic_istream&))
{
    return pf(*this);
}

// 0033dd84; w 003406e8
template <class C> basic_istream<C>& basic_istream<C>::operator>>(__ios_type& (*pf)(__ios_type&))
{
    pf(*this);
    return *this;
}

// 0033dda4; w 00340708
template <class C> basic_istream<C>& basic_istream<C>::operator>>(ios_base& (*pf)(ios_base&))
{
    pf(*this);
    return *this;
}

// 0033ddc4; w 00340728
template <class C> streamsize basic_istream<C>::gcount() const
{
    return _M_gcount;
}

// 0033f8f8 + 0x130 * i for unsigned short, unsigned int, long, unsigned long, bool, long long,
// unsigned long long, float, double, long double, void*; w 003423f8 + 0x130 * i
template <class C> template <class V> basic_istream<C>& basic_istream<C>::_M_extract(V& v)
{
    sentry cerb(*this, false);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const __num_get_type& ng = __check_facet(this->_M_num_get);
            ng.get(istreambuf_iterator<C>(this->rdbuf()), istreambuf_iterator<C>(0), *this, err, v);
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

// 0033f0a8 or 0033f1e0 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::operator>>(short& n)
{
    sentry cerb(*this, false);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            long l;
            const __num_get_type& ng = __check_facet(this->_M_num_get);
            ng.get(istreambuf_iterator<C>(this->rdbuf()), istreambuf_iterator<C>(0), *this, err, l);
            // lwg 696
            if (l < SHRT_MIN) {
                err |= ios_base::failbit;
                n = SHRT_MIN;
            } else if (l > SHRT_MAX) {
                err |= ios_base::failbit;
                n = SHRT_MAX;
            } else
                n = short(l);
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

// 0033f0a8 or 0033f1e0 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::operator>>(int& n)
{
    sentry cerb(*this, false);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            long l;
            const __num_get_type& ng = __check_facet(this->_M_num_get);
            ng.get(istreambuf_iterator<C>(this->rdbuf()), istreambuf_iterator<C>(0), *this, err, l);
            // long is int on the device, the range checks only matter on 64-bit hosts
            if (l < INT_MIN) {
                err |= ios_base::failbit;
                n = INT_MIN;
            } else if (l > INT_MAX) {
                err |= ios_base::failbit;
                n = INT_MAX;
            } else
                n = int(l);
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

// 0033efa8; w 00341888 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::operator>>(__streambuf_type* sbout)
{
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this, false);
    if (cerb && sbout) {
        try {
            bool ineof;
            if (!__copy_streambufs_eof(this->rdbuf(), sbout, ineof))
                err |= ios_base::failbit;
            if (ineof)
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::failbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::failbit);
        }
    } else if (!sbout)
        err |= ios_base::failbit;
    if (err)
        this->setstate(err);
    return *this;
}

// 0033ee88; w 00341764 (not counted)
template <class C> int basic_istream<C>::get()
{
    const int_type eof = __streambuf_type::eof();
    int_type c = eof;
    _M_gcount = 0;
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this, true);
    if (cerb) {
        try {
            c = this->rdbuf()->sbumpc();
            if (c != eof)
                _M_gcount = 1;
            else
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    if (!_M_gcount)
        err |= ios_base::failbit;
    if (err)
        this->setstate(err);
    return c;
}

// 0033ed5c; w 0034163c (not counted)
template <class C> basic_istream<C>& basic_istream<C>::get(char_type& c)
{
    _M_gcount = 0;
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this, true);
    if (cerb) {
        try {
            const int_type cb = this->rdbuf()->sbumpc();
            if (cb != __streambuf_type::eof()) {
                _M_gcount = 1;
                c = char_type(cb);
            } else
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    if (!_M_gcount)
        err |= ios_base::failbit;
    if (err)
        this->setstate(err);
    return *this;
}

// 0033eb14; w 00341418 (+ landing pad 0034158c)
template <class C> basic_istream<C>& basic_istream<C>::get(char_type* s, streamsize n, char_type delim)
{
    _M_gcount = 0;
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this, true);
    if (cerb) {
        try {
            const int_type idelim = __streambuf_type::to_int(delim);
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();
            int_type c = sb->sgetc();

            while (_M_gcount + 1 < n && c != eof && c != idelim) {
                *s++ = char_type(c);
                ++_M_gcount;
                c = sb->snextc();
            }
            if (c == eof)
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    // lwg 243
    if (n > 0)
        *s = char_type();
    if (!_M_gcount)
        err |= ios_base::failbit;
    if (err)
        this->setstate(err);
    return *this;
}

// 0033ece8; w 003415ec (not counted)
template <class C> basic_istream<C>& basic_istream<C>::get(char_type* s, streamsize n)
{
    return this->get(s, n, this->widen('\n'));
}

// 0033e8a4 (+ landing pad 0033ea50); w 00341208 (+ 00341370)
template <class C> basic_istream<C>& basic_istream<C>::get(__streambuf_type& sb, char_type delim)
{
    _M_gcount = 0;
    ios_base::iostate err = ios_base::goodbit;
    sentry cerb(*this, true);
    if (cerb) {
        try {
            const int_type idelim = __streambuf_type::to_int(delim);
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* this_sb = this->rdbuf();
            int_type c = this_sb->sgetc();
            char_type c2 = char_type(c);

            while (c != eof && c != idelim && sb.sputc(c2) != eof) {
                ++_M_gcount;
                c = this_sb->snextc();
                c2 = char_type(c);
            }
            if (c == eof)
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    if (!_M_gcount)
        err |= ios_base::failbit;
    if (err)
        this->setstate(err);
    return *this;
}

// 0033eab0; w 003413cc (not counted)
template <class C> basic_istream<C>& basic_istream<C>::get(__streambuf_type& sb)
{
    return this->get(sb, this->widen('\n'));
}

// 0033ddcc; w 00340734 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::getline(char_type* s, streamsize n)
{
    return this->getline(s, n, this->widen('\n'));
}

// 0033e7ac (+ landing pad 0033e84c); w 0034110c (+ 003411b0)
template <class C> basic_istream<C>& basic_istream<C>::ignore()
{
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();

            if (sb->sbumpc() == eof)
                err |= ios_base::eofbit;
            else
                _M_gcount = 1;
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

// 00373e34 (+ landing pad 00373fe0); w 0037403c (+ 003741ec)
template <class C> basic_istream<C>& basic_istream<C>::ignore(streamsize n)
{
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb && n > 0) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();
            int_type c = sb->sgetc();

            bool large_ignore = false;
            while (true) {
                while (_M_gcount < n && c != eof) {
                    ++_M_gcount;
                    c = sb->snextc();
                }
                if (n == INT_MAX && c != eof) {
                    _M_gcount = INT_MIN;
                    large_ignore = true;
                } else
                    break;
            }

            if (large_ignore)
                _M_gcount = INT_MAX;

            if (c == eof)
                err |= ios_base::eofbit;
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

// generic version, the binary only has the istream.cc specializations
template <class C> basic_istream<C>& basic_istream<C>::ignore(streamsize n, int_type delim)
{
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb && n > 0) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();
            int_type c = sb->sgetc();

            bool large_ignore = false;
            while (true) {
                while (_M_gcount < n && c != eof && c != delim) {
                    ++_M_gcount;
                    c = sb->snextc();
                }
                if (n == INT_MAX && c != eof && c != delim) {
                    _M_gcount = INT_MIN;
                    large_ignore = true;
                } else
                    break;
            }

            if (large_ignore)
                _M_gcount = INT_MAX;

            if (c == eof)
                err |= ios_base::eofbit;
            else if (c == delim) {
                if (_M_gcount < INT_MAX)
                    ++_M_gcount;
                sb->sbumpc();
            }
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

// 0033e6b4; w 00341010 (not counted)
template <class C> int basic_istream<C>::peek()
{
    int_type c = __streambuf_type::eof();
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            c = this->rdbuf()->sgetc();
            if (c == __streambuf_type::eof())
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
        if (err)
            this->setstate(err);
    }
    return c;
}

// 0033e5cc; w 00340f28 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::read(char_type* s, streamsize n)
{
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            _M_gcount = this->rdbuf()->sgetn(s, n);
            if (_M_gcount != n)
                err |= (ios_base::eofbit | ios_base::failbit);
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

// 0033e49c; w 00340df4 (not counted)
template <class C> streamsize basic_istream<C>::readsome(char_type* s, streamsize n)
{
    _M_gcount = 0;
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const streamsize num = this->rdbuf()->in_avail();
            if (num > 0)
                _M_gcount = this->rdbuf()->sgetn(s, num < n ? num : n);
            else if (num == -1)
                err |= ios_base::eofbit;
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
        if (err)
            this->setstate(err);
    }
    return _M_gcount;
}

// 0033e384; w 00340cd4 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::putback(char_type c)
{
    _M_gcount = 0;
    // n3168: clear eofbit
    this->clear(this->rdstate() & ~ios_base::eofbit);
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();
            if (!sb || sb->sputbackc(c) == eof)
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

// 0033e274; w 00340bbc (not counted)
template <class C> basic_istream<C>& basic_istream<C>::unget()
{
    _M_gcount = 0;
    this->clear(this->rdstate() & ~ios_base::eofbit);
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int_type eof = __streambuf_type::eof();
            __streambuf_type* sb = this->rdbuf();
            if (!sb || sb->sungetc() == eof)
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

// 0033e184 (+ landing pad 0033e210); w 00340acc (+ 00340b58)
template <class C> int basic_istream<C>::sync()
{
    int ret = -1;
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            __streambuf_type* sb = this->rdbuf();
            if (sb) {
                if (sb->pubsync() == -1)
                    err |= ios_base::badbit;
                else
                    ret = 0;
            }
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
        if (err)
            this->setstate(err);
    }
    return ret;
}

// 0033e094 (+ landing pad 0033e12c); w 003409dc (+ 00340a74)
template <class C> streampos basic_istream<C>::tellg()
{
    pos_type ret = pos_type(-1);
    sentry cerb(*this, true);
    if (cerb) {
        try {
            if (!this->fail())
                ret = this->rdbuf()->pubseekoff(0, ios_base::cur, ios_base::in);
        } catch (__forced_unwind&) {
            this->_M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            this->_M_setstate(ios_base::badbit);
        }
    }
    return ret;
}

// 0033f48c; w 00341d6c (not counted)
template <class C> basic_istream<C>& basic_istream<C>::seekg(pos_type pos)
{
    this->clear(this->rdstate() & ~ios_base::eofbit);
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            if (!this->fail()) {
                const pos_type p = this->rdbuf()->pubseekpos(pos, ios_base::in);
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
    }
    return *this;
}

// 0033f364; w 00341c44 (not counted)
template <class C> basic_istream<C>& basic_istream<C>::seekg(off_type off, ios_base::seekdir dir)
{
    this->clear(this->rdstate() & ~ios_base::eofbit);
    sentry cerb(*this, true);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            if (!this->fail()) {
                const pos_type p = this->rdbuf()->pubseekoff(off, dir, ios_base::in);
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
    }
    return *this;
}

// 0033f6cc; w 00341fc8 (not counted)
template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, C& c)
{
    typename basic_istream<C>::sentry cerb(in, false);
    if (cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const int cb = in.rdbuf()->sbumpc();
            if (cb != basic_streambuf<C>::eof())
                c = C(cb);
            else
                err |= (ios_base::eofbit | ios_base::failbit);
        } catch (__forced_unwind&) {
            in._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            in._M_setstate(ios_base::badbit);
        }
        if (err)
            in.setstate(err);
    }
    return in;
}

// w 003420bc (not counted; char is in istream_spec.cpp)
template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, C* s)
{
    typedef basic_streambuf<C> __streambuf_type;
    streamsize extracted = 0;
    ios_base::iostate err = ios_base::goodbit;
    typename basic_istream<C>::sentry cerb(in, false);
    if (cerb) {
        try {
            streamsize num = in.width();
            if (num <= 0)
                num = INT_MAX;

            const ctype<C>& ct = use_facet<ctype<C>>(in._M_getloc());

            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = in.rdbuf();
            int c = sb->sgetc();

            while (extracted < num - 1 && c != eof && !ct.is(ctype_base::space, C(c))) {
                *s++ = C(c);
                ++extracted;
                c = sb->snextc();
            }
            if (c == eof)
                err |= ios_base::eofbit;

            // lwg 68
            *s = C();
            in.width(0);
        } catch (__forced_unwind&) {
            in._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            in._M_setstate(ios_base::badbit);
        }
    }
    if (!extracted)
        err |= ios_base::failbit;
    if (err)
        in.setstate(err);
    return in;
}

// 0033f5d0; w 00341eb0 (not counted)
template <class C> basic_istream<C>& ws(basic_istream<C>& in)
{
    typedef basic_streambuf<C> __streambuf_type;
    const ctype<C>& ct = use_facet<ctype<C>>(in._M_getloc());
    const int eof = __streambuf_type::eof();
    __streambuf_type* sb = in.rdbuf();
    int c = sb->sgetc();

    while (c != eof && ct.is(ctype_base::space, C(c)))
        c = sb->snextc();

    if (c == eof)
        in.setstate(ios_base::eofbit);
    return in;
}

template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, basic_string<C>& str)
{
    typedef typename basic_string<C>::size_type size_type;
    size_type extracted = 0;
    ios_base::iostate err = ios_base::goodbit;
    typename basic_istream<C>::sentry cerb(in, false);
    if (cerb) {
        try {
            // avoid reallocation for the common case
            str.erase();
            C buf[128];
            size_type len = 0;
            const streamsize w = in.width();
            const size_type n = w > 0 ? static_cast<size_type>(w) : str.max_size();
            const ctype<C>& ct = use_facet<ctype<C>>(in._M_getloc());
            const int eof = basic_streambuf<C>::eof();
            int c = in.rdbuf()->sgetc();

            while (extracted < n && c != eof && !ct.is(ctype_base::space, C(c))) {
                if (len == sizeof(buf) / sizeof(C)) {
                    str.append(buf, sizeof(buf) / sizeof(C));
                    len = 0;
                }
                buf[len++] = C(c);
                ++extracted;
                c = in.rdbuf()->snextc();
            }
            str.append(buf, len);

            if (c == eof)
                err |= ios_base::eofbit;
            in.width(0);
        } catch (__forced_unwind&) {
            in._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            in._M_setstate(ios_base::badbit);
        }
    }
    if (!extracted)
        err |= ios_base::failbit;
    if (err)
        in.setstate(err);
    return in;
}

// 0033f7d0; w 003422f0 (not counted)
template <class C> basic_istream<C>& getline(basic_istream<C>& in, basic_string<C>& str)
{
    return getline(in, str, in.widen('\n'));
}

#define RT_ISTREAM_INST(C)                                                                                              \
    template class basic_istream<C>;                                                                                   \
    template basic_istream<C>& basic_istream<C>::_M_extract(unsigned short&);                                          \
    template basic_istream<C>& basic_istream<C>::_M_extract(unsigned int&);                                            \
    template basic_istream<C>& basic_istream<C>::_M_extract(long&);                                                    \
    template basic_istream<C>& basic_istream<C>::_M_extract(unsigned long&);                                           \
    template basic_istream<C>& basic_istream<C>::_M_extract(bool&);                                                    \
    template basic_istream<C>& basic_istream<C>::_M_extract(long long&);                                               \
    template basic_istream<C>& basic_istream<C>::_M_extract(unsigned long long&);                                      \
    template basic_istream<C>& basic_istream<C>::_M_extract(float&);                                                   \
    template basic_istream<C>& basic_istream<C>::_M_extract(double&);                                                  \
    template basic_istream<C>& basic_istream<C>::_M_extract(long double&);                                             \
    template basic_istream<C>& basic_istream<C>::_M_extract(void*&);                                                   \
    template basic_istream<C>& operator>>(basic_istream<C>&, C&);                                                      \
    template basic_istream<C>& ws(basic_istream<C>&);                                                                  \
    template basic_istream<C>& getline(basic_istream<C>&, basic_string<C>&);

RT_ISTREAM_INST(char)
RT_ISTREAM_INST(wchar_t)
template basic_istream<wchar_t>& operator>>(basic_istream<wchar_t>&, wchar_t*);
template basic_istream<wchar_t>& operator>>(basic_istream<wchar_t>&, basic_string<wchar_t>&);

} // namespace zamf_rt
