// gnustl (gcc 4.6) <fstream>: basic_ifstream, basic_ofstream, basic_fstream (basic_filebuf is main's rt_filebuf.h).
#pragma once

#include "rt_filebuf.h"
#include "rt_streams.h"

namespace zamf_rt {

template <class C> class basic_ifstream : public basic_istream<C> {
public:
    typedef basic_filebuf<C> __filebuf_type;
    typedef basic_istream<C> __istream_type;

    __filebuf_type _M_filebuf; // +0x08

    basic_ifstream();
    explicit basic_ifstream(const char* s, ios_base::openmode mode = ios_base::in);
    explicit basic_ifstream(const string& s, ios_base::openmode mode = ios_base::in);
    virtual ~basic_ifstream();

    __filebuf_type* rdbuf() const { return const_cast<__filebuf_type*>(&_M_filebuf); }
    bool is_open() { return _M_filebuf.is_open(); }
    bool is_open() const { return _M_filebuf.is_open(); }
    void open(const char* s, ios_base::openmode mode = ios_base::in);
    void open(const string& s, ios_base::openmode mode = ios_base::in);
    void close();
};

template <class C> class basic_ofstream : public basic_ostream<C> {
public:
    typedef basic_filebuf<C> __filebuf_type;
    typedef basic_ostream<C> __ostream_type;

    __filebuf_type _M_filebuf; // +0x04

    basic_ofstream();
    explicit basic_ofstream(const char* s, ios_base::openmode mode = ios_base::out | ios_base::trunc);
    explicit basic_ofstream(const string& s, ios_base::openmode mode = ios_base::out | ios_base::trunc);
    virtual ~basic_ofstream();

    __filebuf_type* rdbuf() const { return const_cast<__filebuf_type*>(&_M_filebuf); }
    bool is_open() { return _M_filebuf.is_open(); }
    bool is_open() const { return _M_filebuf.is_open(); }
    void open(const char* s, ios_base::openmode mode = ios_base::out | ios_base::trunc);
    void open(const string& s, ios_base::openmode mode = ios_base::out | ios_base::trunc);
    void close();
};

template <class C> class basic_fstream : public basic_iostream<C> {
public:
    typedef basic_filebuf<C> __filebuf_type;
    typedef basic_iostream<C> __iostream_type;

    __filebuf_type _M_filebuf; // +0x0c

    basic_fstream();
    explicit basic_fstream(const char* s, ios_base::openmode mode = ios_base::in | ios_base::out);
    explicit basic_fstream(const string& s, ios_base::openmode mode = ios_base::in | ios_base::out);
    virtual ~basic_fstream();

    __filebuf_type* rdbuf() const { return const_cast<__filebuf_type*>(&_M_filebuf); }
    bool is_open() { return _M_filebuf.is_open(); }
    bool is_open() const { return _M_filebuf.is_open(); }
    void open(const char* s, ios_base::openmode mode = ios_base::in | ios_base::out);
    void open(const string& s, ios_base::openmode mode = ios_base::in | ios_base::out);
    void close();
};

typedef basic_ifstream<char> ifstream;
typedef basic_ofstream<char> ofstream;
typedef basic_fstream<char> fstream;
typedef basic_ifstream<wchar_t> wifstream;
typedef basic_ofstream<wchar_t> wofstream;
typedef basic_fstream<wchar_t> wfstream;

} // namespace zamf_rt
