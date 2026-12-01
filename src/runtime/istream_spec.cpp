// gnustl istream.cc: the char and wchar_t specializations that read straight from the get area (the friend
// access to _M_in_cur / _M_in_end is written as direct member use).
// The char and wchar_t bodies are the same source; the shared parts are templates here.
#include "rt_eh.h"
#include "rt_streams.h"

#include <limits.h>

namespace zamf_rt {

using __cxxabiv1::__forced_unwind;

template <class C> static basic_istream<C>& L_GetlineBuf(basic_istream<C>& is, C* s, streamsize n, C delim)
{
    typedef basic_streambuf<C> __streambuf_type;
    is._M_gcount = 0;
    ios_base::iostate err = ios_base::goodbit;
    typename basic_istream<C>::sentry cerb(is, true);
    if (cerb) {
        try {
            const int idelim = __streambuf_type::to_int(delim);
            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = is.rdbuf();
            int c = sb->sgetc();

            while (is._M_gcount + 1 < n && c != eof && c != idelim) {
                streamsize size = sb->_M_in_end - sb->_M_in_cur;
                if (n - is._M_gcount - 1 < size)
                    size = n - is._M_gcount - 1;
                if (size > 1) {
                    const C* p = char_traits<C>::find(sb->_M_in_cur, size, delim);
                    if (p)
                        size = p - sb->_M_in_cur;
                    char_traits<C>::copy(s, sb->_M_in_cur, size);
                    s += size;
                    sb->_M_in_cur += size; // __safe_gbump
                    is._M_gcount += size;
                    c = sb->sgetc();
                } else {
                    *s++ = C(c);
                    ++is._M_gcount;
                    c = sb->snextc();
                }
            }

            if (c == eof)
                err |= ios_base::eofbit;
            else if (c == idelim) {
                ++is._M_gcount;
                sb->sbumpc();
            } else
                err |= ios_base::failbit;
        } catch (__forced_unwind&) {
            is._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            is._M_setstate(ios_base::badbit);
        }
    }
    // lwg 243
    if (n > 0)
        *s = C();
    if (!is._M_gcount)
        err |= ios_base::failbit;
    if (err)
        is.setstate(err);
    return is;
}

template <class C> static basic_istream<C>& L_IgnoreBuf(basic_istream<C>& is, streamsize n, int delim)
{
    typedef basic_streambuf<C> __streambuf_type;
    if (delim == __streambuf_type::eof())
        return is.ignore(n);

    is._M_gcount = 0;
    typename basic_istream<C>::sentry cerb(is, true);
    if (n > 0 && cerb) {
        ios_base::iostate err = ios_base::goodbit;
        try {
            const C cdelim = C(delim);
            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = is.rdbuf();
            int c = sb->sgetc();

            bool large_ignore = false;
            while (true) {
                while (is._M_gcount < n && c != eof && c != delim) {
                    streamsize size = sb->_M_in_end - sb->_M_in_cur;
                    if (n - is._M_gcount < size)
                        size = n - is._M_gcount;
                    if (size > 1) {
                        const C* p = char_traits<C>::find(sb->_M_in_cur, size, cdelim);
                        if (p)
                            size = p - sb->_M_in_cur;
                        sb->_M_in_cur += size; // __safe_gbump
                        is._M_gcount += size;
                        c = sb->sgetc();
                    } else {
                        ++is._M_gcount;
                        c = sb->snextc();
                    }
                }
                if (n == INT_MAX && c != eof && c != delim) {
                    is._M_gcount = INT_MIN;
                    large_ignore = true;
                } else
                    break;
            }

            if (large_ignore)
                is._M_gcount = INT_MAX;

            if (c == eof)
                err |= ios_base::eofbit;
            else if (c == delim) {
                if (is._M_gcount < INT_MAX)
                    ++is._M_gcount;
                sb->sbumpc();
            }
        } catch (__forced_unwind&) {
            is._M_setstate(ios_base::badbit);
            throw;
        } catch (...) {
            is._M_setstate(ios_base::badbit);
        }
        if (err)
            is.setstate(err);
    }
    return is;
}

template <class C> static basic_istream<C>& L_GetlineString(basic_istream<C>& in, basic_string<C>& str, C delim)
{
    typedef basic_streambuf<C> __streambuf_type;
    typedef typename basic_string<C>::size_type size_type;
    size_type extracted = 0;
    const size_type n = str.max_size();
    ios_base::iostate err = ios_base::goodbit;
    typename basic_istream<C>::sentry cerb(in, true);
    if (cerb) {
        try {
            str.erase();
            const int idelim = __streambuf_type::to_int(delim);
            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = in.rdbuf();
            int c = sb->sgetc();

            while (extracted < n && c != eof && c != idelim) {
                streamsize size = sb->_M_in_end - sb->_M_in_cur;
                if (streamsize(n - extracted) < size)
                    size = n - extracted;
                if (size > 1) {
                    const C* p = char_traits<C>::find(sb->_M_in_cur, size, delim);
                    if (p)
                        size = p - sb->_M_in_cur;
                    str.append(sb->_M_in_cur, size);
                    sb->_M_in_cur += size; // __safe_gbump
                    extracted += size;
                    c = sb->sgetc();
                } else {
                    str += C(c);
                    ++extracted;
                    c = sb->snextc();
                }
            }

            if (c == eof)
                err |= ios_base::eofbit;
            else if (c == idelim) {
                ++extracted;
                sb->sbumpc();
            } else
                err |= ios_base::failbit;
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

// 003706f0
template <> basic_istream<char>& basic_istream<char>::getline(char* s, streamsize n, char delim)
{
    return L_GetlineBuf(*this, s, n, delim);
}

// 00370950 (counted range 003708f4 starts in getline's landing pads)
template <> basic_istream<char>& basic_istream<char>::ignore(streamsize n, int delim)
{
    return L_IgnoreBuf(*this, n, delim);
}

// 00370bd8 (not counted)
template <> basic_istream<char>& operator>>(basic_istream<char>& in, char* s)
{
    typedef basic_streambuf<char> __streambuf_type;
    streamsize extracted = 0;
    ios_base::iostate err = ios_base::goodbit;
    basic_istream<char>::sentry cerb(in, false);
    if (cerb) {
        try {
            streamsize num = in.width();
            if (num <= 0)
                num = INT_MAX;

            const ctype<char>& ct = use_facet<ctype<char>>(in.getloc());

            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = in.rdbuf();
            int c = sb->sgetc();

            while (extracted < num - 1 && c != eof && !ct.is(ctype_base::space, char(c))) {
                streamsize size = sb->_M_in_end - sb->_M_in_cur;
                if (num - extracted - 1 < size)
                    size = num - extracted - 1;
                if (size > 1) {
                    size = ct.scan_is(ctype_base::space, sb->_M_in_cur + 1, sb->_M_in_cur + size) - sb->_M_in_cur;
                    char_traits<char>::copy(s, sb->_M_in_cur, size);
                    s += size;
                    sb->_M_in_cur += size; // __safe_gbump
                    extracted += size;
                    c = sb->sgetc();
                } else {
                    *s++ = char(c);
                    ++extracted;
                    c = sb->snextc();
                }
            }

            if (c == eof)
                err |= ios_base::eofbit;

            // lwg 68
            *s = char();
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

// 00370ebc (not counted)
template <> basic_istream<char>& operator>>(basic_istream<char>& in, basic_string<char>& str)
{
    typedef basic_streambuf<char> __streambuf_type;
    typedef basic_string<char>::size_type size_type;
    size_type extracted = 0;
    ios_base::iostate err = ios_base::goodbit;
    basic_istream<char>::sentry cerb(in, false);
    if (cerb) {
        try {
            str.erase();
            const streamsize w = in.width();
            const size_type n = w > 0 ? static_cast<size_type>(w) : str.max_size();
            const ctype<char>& ct = use_facet<ctype<char>>(in.getloc());
            const int eof = __streambuf_type::eof();
            __streambuf_type* sb = in.rdbuf();
            int c = sb->sgetc();

            while (extracted < n && c != eof && !ct.is(ctype_base::space, char(c))) {
                streamsize size = sb->_M_in_end - sb->_M_in_cur;
                if (streamsize(n - extracted) < size)
                    size = n - extracted;
                if (size > 1) {
                    size = ct.scan_is(ctype_base::space, sb->_M_in_cur + 1, sb->_M_in_cur + size) - sb->_M_in_cur;
                    str.append(sb->_M_in_cur, size);
                    sb->_M_in_cur += size; // __safe_gbump
                    extracted += size;
                    c = sb->sgetc();
                } else {
                    str += char(c);
                    ++extracted;
                    c = sb->snextc();
                }
            }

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

// 00371214
template <> basic_istream<char>& getline(basic_istream<char>& in, basic_string<char>& str, char delim)
{
    return L_GetlineString(in, str, delim);
}

// 00371504
template <> basic_istream<wchar_t>& basic_istream<wchar_t>::getline(wchar_t* s, streamsize n, wchar_t delim)
{
    return L_GetlineBuf(*this, s, n, delim);
}

// 00371784 (counted range 00371728 starts in getline's landing pads)
template <> basic_istream<wchar_t>& basic_istream<wchar_t>::ignore(streamsize n, int delim)
{
    return L_IgnoreBuf(*this, n, delim);
}

// 00371a1c (counted 003719b8 is the tail of ignore's landing pads)
template <> basic_istream<wchar_t>& getline(basic_istream<wchar_t>& in, basic_string<wchar_t>& str, wchar_t delim)
{
    return L_GetlineString(in, str, delim);
}

} // namespace zamf_rt
