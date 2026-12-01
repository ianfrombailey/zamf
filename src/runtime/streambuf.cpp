// gnustl streambuf.cc / bits/streambuf.tcc: basic_streambuf<char> and <wchar_t> members.
#include "rt_ios.h"

namespace zamf_rt {

// 00357884 (landing pad 003578c8); w 00357cd4 (landing pad 00357d18)
template <class C> locale basic_streambuf<C>::pubimbue(const locale& loc)
{
    locale tmp(this->getloc());
    this->imbue(loc);
    _M_buf_locale = loc;
    return tmp;
}

// 0035777c; w 003575d4
template <class C> streamsize basic_streambuf<C>::xsgetn(char_type* s, streamsize n)
{
    streamsize ret = 0;
    while (ret < n) {
        const streamsize buf_len = this->egptr() - this->gptr();
        if (buf_len) {
            const streamsize remaining = n - ret;
            const streamsize len = buf_len < remaining ? buf_len : remaining;
            traits_type::copy(s, this->gptr(), len);
            ret += len;
            s += len;
            this->gbump(len);
        }

        if (ret < n) {
            const int_type c = this->uflow();
            if (!eq_int(c, eof())) {
                *s++ = (char_type)c;
                ++ret;
            } else
                break;
        }
    }
    return ret;
}

// w 00357524
template <class C> streamsize basic_streambuf<C>::xsputn(const char_type* s, streamsize n)
{
    streamsize ret = 0;
    while (ret < n) {
        const streamsize buf_len = this->epptr() - this->pptr();
        if (buf_len) {
            const streamsize remaining = n - ret;
            const streamsize len = buf_len < remaining ? buf_len : remaining;
            traits_type::copy(this->pptr(), s, len);
            ret += len;
            s += len;
            this->pbump(len);
        }

        if (ret < n) {
            int_type c = this->overflow(to_int(*s));
            if (!eq_int(c, eof())) {
                ++ret;
                ++s;
            } else
                break;
        }
    }
    return ret;
}

// the out-of-line inline members (char, then wchar_t):
// pubsetbuf 003578ec/00357d3c, pubseekoff 00357900/00357d50, pubseekpos 00357934/00357d84,
// pubsync 00357990/00357de0, in_avail 003579a4/00357df4, snextc 003579d0/00357e24, sbumpc 00357a30/00357e84,
// sgetn 00357a90/00357ee4, sputbackc 00357aa4/00357ef8, sungetc 00357ae0/00357f40, sputc 00357b14/00357f74,
// sputn 00357b54/00357fa8, basic_streambuf() 00357b68/00357fbc, the copy constructor 00357c64 (gcc 4.6 copies
// _M_out_cur into _M_out_end), ~basic_streambuf 003576ac/00357684, deleting 00357824.
// streambuf.cc specializations (same source for both): copy the get area in blocks, else one char at a time.
// 00371d04
template <> streamsize __copy_streambufs_eof(basic_streambuf<char>* sbin, basic_streambuf<char>* sbout, bool& ineof)
{
    typedef basic_streambuf<char> sb_type;
    streamsize ret = 0;
    ineof = true;
    int c = sbin->sgetc();
    while (c != sb_type::eof()) {
        const streamsize n = sbin->_M_in_end - sbin->_M_in_cur;
        if (n > 1) {
            const streamsize wrote = sbout->sputn(sbin->_M_in_cur, n);
            sbin->_M_in_cur += wrote; // __safe_gbump
            ret += wrote;
            if (wrote < n) {
                ineof = false;
                break;
            }
            c = sbin->underflow();
        } else {
            c = sbout->sputc(char(c));
            if (c == sb_type::eof()) {
                ineof = false;
                break;
            }
            ++ret;
            c = sbin->snextc();
        }
    }
    return ret;
}

// 00371e60
template <> streamsize __copy_streambufs_eof(basic_streambuf<wchar_t>* sbin, basic_streambuf<wchar_t>* sbout, bool& ineof)
{
    typedef basic_streambuf<wchar_t> sb_type;
    streamsize ret = 0;
    ineof = true;
    int c = sbin->sgetc();
    while (c != sb_type::eof()) {
        const streamsize n = sbin->_M_in_end - sbin->_M_in_cur;
        if (n > 1) {
            const streamsize wrote = sbout->sputn(sbin->_M_in_cur, n);
            sbin->_M_in_cur += wrote; // __safe_gbump
            ret += wrote;
            if (wrote < n) {
                ineof = false;
                break;
            }
            c = sbin->underflow();
        } else {
            c = sbout->sputc(wchar_t(c));
            if (c == sb_type::eof()) {
                ineof = false;
                break;
            }
            ++ret;
            c = sbin->snextc();
        }
    }
    return ret;
}

template class basic_streambuf<char>;
template class basic_streambuf<wchar_t>;
template class istreambuf_iterator<char>;
template class istreambuf_iterator<wchar_t>;
template class ostreambuf_iterator<char>;
template class ostreambuf_iterator<wchar_t>;

} // namespace zamf_rt
