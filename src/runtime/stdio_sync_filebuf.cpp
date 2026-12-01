// gnustl ext/stdio_sync_filebuf.h members for char and wchar_t.
#include "rt_stdio_sync_filebuf.h"

#include <wchar.h>

namespace zamf_rt {

template <> stdio_sync_filebuf<char>::int_type stdio_sync_filebuf<char>::syncgetc()
{
    return ::getc(_M_file);
}

template <> stdio_sync_filebuf<char>::int_type stdio_sync_filebuf<char>::syncungetc(int_type c)
{
    return ::ungetc(c, _M_file);
}

template <> stdio_sync_filebuf<char>::int_type stdio_sync_filebuf<char>::syncputc(int_type c)
{
    return ::putc(c, _M_file);
}

// 00352c60
template <> streamsize stdio_sync_filebuf<char>::xsgetn(char* s, streamsize n)
{
    streamsize ret = ::fread(s, 1, n, _M_file);
    if (ret > 0)
        _M_unget_buf = to_int(s[ret - 1]);
    else
        _M_unget_buf = eof();
    return ret;
}

// 00352c50
template <> streamsize stdio_sync_filebuf<char>::xsputn(const char* s, streamsize n)
{
    return ::fwrite(s, 1, n, _M_file);
}

template <> stdio_sync_filebuf<wchar_t>::int_type stdio_sync_filebuf<wchar_t>::syncgetc()
{
    return ::getwc(_M_file);
}

template <> stdio_sync_filebuf<wchar_t>::int_type stdio_sync_filebuf<wchar_t>::syncungetc(int_type c)
{
    return ::ungetwc(c, _M_file);
}

template <> stdio_sync_filebuf<wchar_t>::int_type stdio_sync_filebuf<wchar_t>::syncputc(int_type c)
{
    return ::putwc(c, _M_file);
}

// 00352b58
template <> streamsize stdio_sync_filebuf<wchar_t>::xsgetn(wchar_t* s, streamsize n)
{
    streamsize ret = 0;
    const int_type eof = base::eof();
    while (n--) {
        int_type c = this->syncgetc();
        if (c == eof)
            break;
        s[ret] = (wchar_t)c;
        ++ret;
    }

    if (ret > 0)
        _M_unget_buf = to_int(s[ret - 1]);
    else
        _M_unget_buf = eof;
    return ret;
}

// 00352ac0
template <> streamsize stdio_sync_filebuf<wchar_t>::xsputn(const wchar_t* s, streamsize n)
{
    streamsize ret = 0;
    const int_type eof = base::eof();
    while (n--) {
        if (this->syncputc(*s++) == eof)
            break;
        ++ret;
    }
    return ret;
}

// the inline virtuals (char, then wchar_t): seekpos 00352908/00352954, seekoff 00352a3c/003529c8,
// sync 00352ab8/00352ab0, uflow 00352c1c/00352b40, underflow 00352c34/00352bc8, pbackfail 00352be4,
// overflow 00352c98/00352ccc, ~stdio_sync_filebuf 003529a0, deleting (wchar_t) 00352d00.
template class stdio_sync_filebuf<char>;
template class stdio_sync_filebuf<wchar_t>;

} // namespace zamf_rt
