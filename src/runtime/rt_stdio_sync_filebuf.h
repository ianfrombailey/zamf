// gnustl <ext/stdio_sync_filebuf.h>: a streambuf straight on a FILE, used by cin/cout/cerr when synced with stdio.
#pragma once

#include "rt_ios.h"

#include <stdio.h>

namespace zamf_rt {

template <class C> class stdio_sync_filebuf : public basic_streambuf<C> {
public:
    typedef basic_streambuf<C> base;
    typedef typename base::int_type int_type;
    typedef typename base::char_type char_type;

    FILE* const _M_file;     // +0x20
    int_type _M_unget_buf;   // +0x24

    explicit stdio_sync_filebuf(FILE* f) : _M_file(f), _M_unget_buf(base::eof()) {}
    FILE* const file() { return this->_M_file; }

protected:
    int_type syncgetc();
    int_type syncungetc(int_type c);
    int_type syncputc(int_type c);

    virtual int_type underflow()
    {
        int_type c = this->syncgetc();
        return this->syncungetc(c);
    }
    virtual int_type uflow()
    {
        _M_unget_buf = this->syncgetc();
        return _M_unget_buf;
    }
    virtual int_type pbackfail(int_type c = base::eof())
    {
        int_type ret;
        const int_type eof = base::eof();
        if (c == eof) {
            if (_M_unget_buf != eof)
                ret = this->syncungetc(_M_unget_buf);
            else
                ret = eof;
        } else
            ret = this->syncungetc(c);
        _M_unget_buf = eof;
        return ret;
    }
    virtual streamsize xsgetn(char_type* s, streamsize n);
    virtual int_type overflow(int_type c = base::eof())
    {
        int_type ret;
        if (c == base::eof()) {
            if (::fflush(_M_file))
                ret = base::eof();
            else
                ret = 0; // not_eof(eof)
        } else
            ret = this->syncputc(c);
        return ret;
    }
    virtual streamsize xsputn(const char_type* s, streamsize n);
    virtual int sync() { return ::fflush(_M_file); }
    virtual streampos seekoff(streamoff off, ios_base::seekdir dir,
                              ios_base::openmode = ios_base::in | ios_base::out)
    {
        streampos ret(streamoff(-1));
        int whence;
        if (dir == ios_base::beg)
            whence = SEEK_SET;
        else if (dir == ios_base::cur)
            whence = SEEK_CUR;
        else
            whence = SEEK_END;
        // no large file support in this build: fseek/ftell on long
        if (!::fseek(_M_file, (long)off, whence))
            ret = streampos(::ftell(_M_file));
        return ret;
    }
    virtual streampos seekpos(streampos pos, ios_base::openmode mode = ios_base::in | ios_base::out)
    {
        return seekoff(streamoff(pos), ios_base::beg, mode);
    }
};

} // namespace zamf_rt
