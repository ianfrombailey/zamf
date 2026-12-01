// gnustl (gcc 4.6) <bits/basic_ios.h>, <istream>, <ostream>: basic_ios, basic_istream, basic_ostream,
// basic_iostream. gnustl is a prebuilt -O2 arm mode library, so small members are inlined into callers.
#pragma once

#include "rt_ctype.h"
#include "rt_facets_io.h"
#include "rt_ios.h"

namespace zamf_rt {

template <class C> class basic_istream;
template <class C> class basic_ostream;

template <class C> class basic_ios : public ios_base {
public:
    typedef C char_type;
    typedef char_traits<C> traits_type;
    typedef int int_type;
    typedef basic_streambuf<C> streambuf_type;
    typedef ctype<C> __ctype_type;
    typedef num_put<C> __num_put_type;
    typedef num_get<C> __num_get_type;

    basic_ostream<C>* _M_tie;           // +0x70
    mutable char_type _M_fill;          // +0x74
    mutable bool _M_fill_init;          // char +0x75, wchar_t +0x78
    streambuf_type* _M_streambuf;       // char +0x78, wchar_t +0x7c
    const __ctype_type* _M_ctype;       // char +0x7c, wchar_t +0x80
    const __num_put_type* _M_num_put;   // char +0x80, wchar_t +0x84
    const __num_get_type* _M_num_get;   // char +0x84, wchar_t +0x88

    operator void*() const { return this->fail() ? 0 : const_cast<basic_ios*>(this); }
    bool operator!() const;
    iostate rdstate() const { return _M_streambuf_state; }
    void clear(iostate state = goodbit);
    void setstate(iostate state) { this->clear(this->rdstate() | state); }
    void _M_setstate(iostate state);
    bool good() const { return this->rdstate() == 0; }
    bool eof() const;
    bool fail() const;
    bool bad() const;
    iostate exceptions() const { return _M_exception; }
    void exceptions(iostate except)
    {
        _M_exception = except;
        this->clear(_M_streambuf_state);
    }

    explicit basic_ios(streambuf_type* sb);
    virtual ~basic_ios() {}

    basic_ostream<C>* tie() const { return _M_tie; }
    basic_ostream<C>* tie(basic_ostream<C>* tiestr)
    {
        basic_ostream<C>* old = _M_tie;
        _M_tie = tiestr;
        return old;
    }
    streambuf_type* rdbuf() const { return _M_streambuf; }
    streambuf_type* rdbuf(streambuf_type* sb);
    basic_ios& copyfmt(const basic_ios& rhs);
    char_type fill() const;
    char_type fill(char_type ch);
    locale imbue(const locale& loc);
    char narrow(char_type c, char dfault) const;
    char_type widen(char c) const;

protected:
    basic_ios();
    void init(streambuf_type* sb);
    void _M_cache_locale(const locale& loc);
};

// bits/localefwd.h __check_facet
template <class F> inline const F& __check_facet(const F* f)
{
    if (!f)
        __throw_bad_cast();
    return *f;
}

typedef basic_ios<char> ios;
typedef basic_ios<wchar_t> wios;

bool uncaught_exception() throw(); // supc.cpp

// streambuf.cc (__copy_streambufs_eof is declared in rt_ios.h)
// 00357cbc (char)
template <class C> streamsize __copy_streambufs(basic_streambuf<C>* sbin, basic_streambuf<C>* sbout)
{
    bool ineof;
    return __copy_streambufs_eof(sbin, sbout, ineof);
}

template <class C> class basic_istream : virtual public basic_ios<C> {
public:
    typedef C char_type;
    typedef char_traits<C> traits_type;
    typedef int int_type;
    typedef streampos pos_type;
    typedef streamoff off_type;
    typedef basic_streambuf<C> __streambuf_type;
    typedef basic_ios<C> __ios_type;
    typedef basic_istream<C> __istream_type;
    typedef num_get<C> __num_get_type;
    typedef ctype<C> __ctype_type;

    streamsize _M_gcount; // +0x04

    // 0033dce0 (+ landing pad 0033dd48); w 00340644 (+ 003406ac), base object w 00340608
    explicit basic_istream(__streambuf_type* sb) : _M_gcount(0) { this->init(sb); }
    virtual ~basic_istream() { _M_gcount = 0; }

    class sentry {
        bool _M_ok;
    public:
        explicit sentry(basic_istream& in, bool noskipws = false);
        operator bool() const { return _M_ok; }
    };

    basic_istream& operator>>(basic_istream& (*pf)(basic_istream&));
    basic_istream& operator>>(__ios_type& (*pf)(__ios_type&));
    basic_istream& operator>>(ios_base& (*pf)(ios_base&));
    basic_istream& operator>>(bool& n) { return _M_extract(n); }
    basic_istream& operator>>(short& n);
    basic_istream& operator>>(unsigned short& n) { return _M_extract(n); }
    basic_istream& operator>>(int& n);
    basic_istream& operator>>(unsigned int& n) { return _M_extract(n); }
    basic_istream& operator>>(long& n) { return _M_extract(n); }
    basic_istream& operator>>(unsigned long& n) { return _M_extract(n); }
    basic_istream& operator>>(long long& n) { return _M_extract(n); }
    basic_istream& operator>>(unsigned long long& n) { return _M_extract(n); }
    basic_istream& operator>>(float& f) { return _M_extract(f); }
    basic_istream& operator>>(double& f) { return _M_extract(f); }
    basic_istream& operator>>(long double& f) { return _M_extract(f); }
    basic_istream& operator>>(void*& p) { return _M_extract(p); }
    basic_istream& operator>>(__streambuf_type* sb);

    streamsize gcount() const;
    int_type get();
    basic_istream& get(char_type& c);
    basic_istream& get(char_type* s, streamsize n, char_type delim);
    basic_istream& get(char_type* s, streamsize n);
    basic_istream& get(__streambuf_type& sb, char_type delim);
    basic_istream& get(__streambuf_type& sb);
    basic_istream& getline(char_type* s, streamsize n, char_type delim);
    basic_istream& getline(char_type* s, streamsize n);
    basic_istream& ignore();
    basic_istream& ignore(streamsize n);
    basic_istream& ignore(streamsize n, int_type delim);
    int_type peek();
    basic_istream& read(char_type* s, streamsize n);
    streamsize readsome(char_type* s, streamsize n);
    basic_istream& putback(char_type c);
    basic_istream& unget();
    int sync();
    pos_type tellg();
    basic_istream& seekg(pos_type pos);
    basic_istream& seekg(off_type off, ios_base::seekdir dir);

protected:
    // 0033de80 (+ landing pad 0033dedc); w 003407c0 (+ 0034081c)
    basic_istream() : _M_gcount(0) { this->init(0); }
    template <class V> basic_istream& _M_extract(V& v);
};

template <class C> class basic_ostream : virtual public basic_ios<C> {
public:
    typedef C char_type;
    typedef char_traits<C> traits_type;
    typedef int int_type;
    typedef streampos pos_type;
    typedef streamoff off_type;
    typedef basic_streambuf<C> __streambuf_type;
    typedef basic_ios<C> __ios_type;
    typedef num_put<C> __num_put_type;

    // 0035334c (+ landing pad 003533ac); w 00355424 (+ 00355484)
    explicit basic_ostream(__streambuf_type* sb) { this->init(sb); }
    virtual ~basic_ostream() {}

    class sentry {
        bool _M_ok;           // +0x00
        basic_ostream& _M_os; // +0x04
    public:
        explicit sentry(basic_ostream& os);
        // 003538f0; w 003559c8
        ~sentry()
        {
            if ((_M_os.flags() & ios_base::unitbuf) && !uncaught_exception()) {
                if (_M_os.rdbuf() && _M_os.rdbuf()->pubsync() == -1)
                    _M_os.setstate(ios_base::badbit);
            }
        }
        operator bool() const { return _M_ok; }
    };

    basic_ostream& operator<<(basic_ostream& (*pf)(basic_ostream&));
    basic_ostream& operator<<(__ios_type& (*pf)(__ios_type&));
    basic_ostream& operator<<(ios_base& (*pf)(ios_base&));
    basic_ostream& operator<<(long n) { return _M_insert(n); }
    basic_ostream& operator<<(unsigned long n) { return _M_insert(n); }
    basic_ostream& operator<<(bool n) { return _M_insert(n); }
    basic_ostream& operator<<(short n);
    basic_ostream& operator<<(unsigned short n) { return _M_insert(static_cast<unsigned long>(n)); }
    basic_ostream& operator<<(int n);
    basic_ostream& operator<<(unsigned int n) { return _M_insert(static_cast<unsigned long>(n)); }
    basic_ostream& operator<<(long long n) { return _M_insert(n); }
    basic_ostream& operator<<(unsigned long long n) { return _M_insert(n); }
    basic_ostream& operator<<(double f) { return _M_insert(f); }
    // 00354ffc; w 0035704c
    basic_ostream& operator<<(float f) { return _M_insert(static_cast<double>(f)); }
    basic_ostream& operator<<(long double f) { return _M_insert(f); }
    basic_ostream& operator<<(const void* p) { return _M_insert(p); }
    basic_ostream& operator<<(__streambuf_type* sb);

    basic_ostream& put(char_type c);
    // 00353420; w 003554f8
    void _M_write(const char_type* s, streamsize n)
    {
        const streamsize put = this->rdbuf()->sputn(s, n);
        if (put != n)
            this->setstate(ios_base::badbit);
    }
    basic_ostream& write(const char_type* s, streamsize n);
    basic_ostream& flush();
    pos_type tellp();
    basic_ostream& seekp(pos_type pos);
    basic_ostream& seekp(off_type off, ios_base::seekdir dir);

protected:
    // 0035380c (+ landing pad 00353864); w 003558e4 (+ 0035593c)
    basic_ostream() { this->init(0); }
    template <class V> basic_ostream& _M_insert(V v);
};

template <class C> class basic_iostream : public basic_istream<C>, public basic_ostream<C> {
public:
    explicit basic_iostream(basic_streambuf<C>* sb) : basic_istream<C>(sb), basic_ostream<C>(sb) {}
    // base object 0033d600; w 0033d96c
    virtual ~basic_iostream() {}

protected:
    // base object 0033d654, complete 0033d6f4 (landing pads 0033d6d4, 0033d798); w 0033d9c0 (+ 0033da40, 0033db04)
    basic_iostream() : basic_istream<C>(), basic_ostream<C>() {}
};

typedef basic_istream<char> istream;
typedef basic_ostream<char> ostream;
typedef basic_iostream<char> iostream;
typedef basic_istream<wchar_t> wistream;
typedef basic_ostream<wchar_t> wostream;
typedef basic_iostream<wchar_t> wiostream;

// ostream_insert.h, ostream (free functions)
template <class C> basic_ostream<C>& __ostream_insert(basic_ostream<C>& out, const C* s, streamsize n);
template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& out, C c);
basic_ostream<wchar_t>& operator<<(basic_ostream<wchar_t>& out, char c);
template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& out, const C* s);
basic_ostream<wchar_t>& operator<<(basic_ostream<wchar_t>& out, const char* s);
basic_ostream<char>& operator<<(basic_ostream<char>& out, signed char c);
basic_ostream<char>& operator<<(basic_ostream<char>& out, unsigned char c);
basic_ostream<char>& operator<<(basic_ostream<char>& out, const signed char* s);
basic_ostream<char>& operator<<(basic_ostream<char>& out, const unsigned char* s);
template <class C> basic_ostream<C>& endl(basic_ostream<C>& os);
template <class C> basic_ostream<C>& ends(basic_ostream<C>& os);
template <class C> basic_ostream<C>& flush(basic_ostream<C>& os);
template <class C> basic_ostream<C>& operator<<(basic_ostream<C>& os, const basic_string<C>& str);

// istream (free functions)
template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, C& c);
template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, C* s);
template <class C> basic_istream<C>& ws(basic_istream<C>& in);
template <class C> basic_istream<C>& operator>>(basic_istream<C>& in, basic_string<C>& str);
template <class C> basic_istream<C>& getline(basic_istream<C>& in, basic_string<C>& str, C delim);
template <class C> basic_istream<C>& getline(basic_istream<C>& in, basic_string<C>& str);

// istream.cc specializations (istream_spec.cpp)
template <> basic_istream<char>& basic_istream<char>::getline(char* s, streamsize n, char delim);
template <> basic_istream<char>& basic_istream<char>::ignore(streamsize n, int delim);
template <> basic_istream<wchar_t>& basic_istream<wchar_t>::getline(wchar_t* s, streamsize n, wchar_t delim);
template <> basic_istream<wchar_t>& basic_istream<wchar_t>::ignore(streamsize n, int delim);
template <> basic_istream<char>& operator>>(basic_istream<char>& in, char* s);
template <> basic_istream<char>& operator>>(basic_istream<char>& in, basic_string<char>& str);
template <> basic_istream<char>& getline(basic_istream<char>& in, basic_string<char>& str, char delim);
template <> basic_istream<wchar_t>& getline(basic_istream<wchar_t>& in, basic_string<wchar_t>& str, wchar_t delim);


} // namespace zamf_rt

namespace zamf_rt {
// globals_io.cc (ios_init.cpp)
extern ostream& cout;
extern istream& cin;
extern ostream& cerr;
extern ostream& clog;
extern wostream& wcout;
extern wistream& wcin;
extern wostream& wcerr;
extern wostream& wclog;
} // namespace zamf_rt
