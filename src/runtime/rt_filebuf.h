// gnustl (gcc 4.6) <fstream> basic_filebuf (fstream.tcc) and <ext/stdio_filebuf.h>, for char and wchar_t.
#pragma once

#include "rt_basic_file.h"
#include "rt_ctype.h"
#include "rt_ios.h"

#include <stdio.h>

namespace zamf_rt {

// ARM size 0x68.
template <class C> class basic_filebuf : public basic_streambuf<C> {
public:
    typedef C char_type;
    typedef char_traits<C> traits_type;
    typedef typename basic_streambuf<C>::int_type int_type;
    typedef typename basic_streambuf<C>::pos_type pos_type;
    typedef typename basic_streambuf<C>::off_type off_type;
    typedef basic_streambuf<C> __streambuf_type;
    typedef basic_filebuf<C> __filebuf_type;
    typedef __basic_file<char> __file_type;
    typedef mbstate_t __state_type;
    typedef codecvt<C, char, __state_type> __codecvt_type;

    __c_lock _M_lock;                   // 0x20
    __file_type _M_file;                // 0x24
    ios_base::openmode _M_mode;         // 0x2c
    __state_type _M_state_beg;          // 0x30
    __state_type _M_state_cur;          // 0x34
    __state_type _M_state_last;         // 0x38
    char_type* _M_buf;                  // 0x3c
    size_t _M_buf_size;                 // 0x40
    bool _M_buf_allocated;              // 0x44
    bool _M_reading;                    // 0x45
    bool _M_writing;                    // 0x46
    char_type _M_pback;                 // 0x47 (char)
    char_type* _M_pback_cur_save;       // 0x48
    char_type* _M_pback_end_save;       // 0x4c
    bool _M_pback_init;                 // 0x50
    const __codecvt_type* _M_codecvt;   // 0x54
    char* _M_ext_buf;                   // 0x58
    streamsize _M_ext_buf_size;         // 0x5c
    const char* _M_ext_next;            // 0x60
    char* _M_ext_end;                   // 0x64

    // the pback buffer holds one put back character apart from the get area.
    void _M_create_pback()
    {
        if (!_M_pback_init) {
            _M_pback_cur_save = this->gptr();
            _M_pback_end_save = this->egptr();
            this->setg(&_M_pback, &_M_pback, &_M_pback + 1);
            _M_pback_init = true;
        }
    }

    void _M_destroy_pback() throw()
    {
        if (_M_pback_init) {
            // how far the get pointer moved in the pback buffer
            _M_pback_cur_save += this->gptr() != this->eback();
            this->setg(_M_buf, _M_pback_cur_save, _M_pback_end_save);
            _M_pback_init = false;
        }
    }

    basic_filebuf();
    virtual ~basic_filebuf();

    bool is_open() const throw() { return _M_file.is_open(); }
    __filebuf_type* open(const char* s, ios_base::openmode mode);
    __filebuf_type* close();
    // 00337914 (char), 0033a6fc (wchar_t)
    __filebuf_type* open(const string& s, ios_base::openmode mode) { return open(s.c_str(), mode); }

protected:
    void _M_allocate_internal_buffer();
    void _M_destroy_internal_buffer() throw();

    virtual streamsize showmanyc();
    virtual int_type underflow();
    virtual int_type pbackfail(int_type c = __streambuf_type::eof());
    virtual int_type overflow(int_type c = __streambuf_type::eof());

    bool _M_convert_to_external(char_type*, streamsize);

    virtual __streambuf_type* setbuf(char_type* s, streamsize n);
    virtual pos_type seekoff(off_type off, ios_base::seekdir way, ios_base::openmode mode = ios_base::in | ios_base::out);
    virtual pos_type seekpos(pos_type pos, ios_base::openmode mode = ios_base::in | ios_base::out);

    pos_type _M_seek(off_type off, ios_base::seekdir way, __state_type state);
    int _M_get_ext_pos(__state_type& state);

    virtual int sync();
    virtual void imbue(const locale& loc);
    virtual streamsize xsgetn(char_type* s, streamsize n);
    virtual streamsize xsputn(const char_type* s, streamsize n);

    bool _M_terminate_output();

    // the get area holds off characters (in mode with off > 0), the put area the whole buffer but one (out mode
    // with off == 0); otherwise both are empty ("uncommitted").
    void _M_set_buffer(streamsize off)
    {
        const bool testin = _M_mode & ios_base::in;
        const bool testout = _M_mode & ios_base::out;

        if (testin && off > 0)
            this->setg(_M_buf, _M_buf, _M_buf + off);
        else
            this->setg(_M_buf, _M_buf, _M_buf);

        if (testout && off == 0 && _M_buf_size > 1)
            this->setp(_M_buf, _M_buf + _M_buf_size - 1);
        else
            this->setp(0, 0);
    }

};

namespace __gnu_cxx {

template <class C> class stdio_filebuf : public basic_filebuf<C> {
public:
    typedef C char_type;

    stdio_filebuf() : basic_filebuf<C>() {}
    stdio_filebuf(int fd, ios_base::openmode mode, size_t size = static_cast<size_t>(BUFSIZ));
    stdio_filebuf(FILE* f, ios_base::openmode mode, size_t size = static_cast<size_t>(BUFSIZ));
    virtual ~stdio_filebuf();

    int fd() { return this->_M_file.fd(); }
    FILE* file() { return this->_M_file.file(); }
};

} // namespace __gnu_cxx

} // namespace zamf_rt
