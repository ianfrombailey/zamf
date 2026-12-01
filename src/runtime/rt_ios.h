// gnustl <bits/ios_base.h>, <streambuf>, <bits/basic_ios.h>: ios_base (ios.cc, ios_init.cc, ios_locale.cc),
// basic_streambuf and basic_ios. failure's members are in exceptions.cpp.
#pragma once

#include "rt_exception.h"
#include "rt_locale.h"

#include <wchar.h>

namespace zamf_rt {

typedef long long streamoff;
typedef int streamsize; // ptrdiff_t on the device

// fpos<mbstate_t>: 16 bytes on the device (offset, state, padding)
template <class S> class fpos {
public:
    streamoff _M_off;
    S _M_state;

    fpos() : _M_off(0), _M_state() {}
    fpos(streamoff off) : _M_off(off), _M_state() {}
    operator streamoff() const { return _M_off; }
    void state(S st) { _M_state = st; }
    S state() const { return _M_state; }
};
typedef fpos<mbstate_t> streampos;

enum _Ios_Fmtflags {
    _S_boolalpha = 1L << 0, _S_dec = 1L << 1, _S_fixed = 1L << 2, _S_hex = 1L << 3, _S_internal = 1L << 4,
    _S_left = 1L << 5, _S_oct = 1L << 6, _S_right = 1L << 7, _S_scientific = 1L << 8, _S_showbase = 1L << 9,
    _S_showpoint = 1L << 10, _S_showpos = 1L << 11, _S_skipws = 1L << 12, _S_unitbuf = 1L << 13,
    _S_uppercase = 1L << 14, _S_adjustfield = _S_left | _S_right | _S_internal,
    _S_basefield = _S_dec | _S_oct | _S_hex, _S_floatfield = _S_scientific | _S_fixed, _S_ios_fmtflags_end = 1L << 16
};
enum _Ios_Openmode {
    _S_app = 1L << 0, _S_ate = 1L << 1, _S_bin = 1L << 2, _S_in = 1L << 3, _S_out = 1L << 4, _S_trunc = 1L << 5,
    _S_ios_openmode_end = 1L << 16
};
enum _Ios_Seekdir { _S_beg = 0, _S_cur = 1, _S_end = 2, _S_ios_seekdir_end = 1L << 16 };

class ios_base {
public:
    class failure : public exception {
        string _M_msg; // 0x04
    public:
        explicit failure(const string& str) throw();
        virtual ~failure() throw();
        virtual const char* what() const throw();
    };

    typedef int fmtflags;
    typedef int iostate;
    typedef int openmode;
    typedef int seekdir;

    static const fmtflags boolalpha = _S_boolalpha, dec = _S_dec, fixed = _S_fixed, hex = _S_hex,
                          internal = _S_internal, left = _S_left, oct = _S_oct, right = _S_right,
                          scientific = _S_scientific, showbase = _S_showbase, showpoint = _S_showpoint,
                          showpos = _S_showpos, skipws = _S_skipws, unitbuf = _S_unitbuf,
                          uppercase = _S_uppercase, adjustfield = _S_adjustfield, basefield = _S_basefield,
                          floatfield = _S_floatfield;
    static const iostate badbit = _S_badbit, eofbit = _S_eofbit, failbit = _S_failbit, goodbit = _S_goodbit;
    static const openmode app = _S_app, ate = _S_ate, binary = _S_bin, in = _S_in, out = _S_out,
                          trunc = _S_trunc;
    static const seekdir beg = _S_beg, cur = _S_cur, end = _S_end;

    enum event { erase_event, imbue_event, copyfmt_event };
    typedef void (*event_callback)(event e, ios_base& b, int i);

    struct _Callback_list {
        _Callback_list* _M_next;   // +0x00
        event_callback _M_fn;      // +0x04
        int _M_index;              // +0x08
        _Atomic_word _M_refcount;  // +0x0c
    };
    struct _Words {
        void* _M_pword;
        long _M_iword;
        _Words() : _M_pword(0), _M_iword(0) {}
    };
    enum { _S_local_word_size = 8 };

    streamsize _M_precision;          // +0x04
    streamsize _M_width;              // +0x08
    fmtflags _M_flags;                // +0x0c
    iostate _M_exception;             // +0x10
    iostate _M_streambuf_state;       // +0x14
    _Callback_list* _M_callbacks;     // +0x18
    _Words _M_word_zero;              // +0x1c
    _Words _M_local_word[_S_local_word_size]; // +0x24
    int _M_word_size;                 // +0x64
    _Words* _M_word;                  // +0x68
    locale _M_ios_locale;             // +0x6c

    fmtflags flags() const { return _M_flags; }
    fmtflags flags(fmtflags f)
    {
        fmtflags old = _M_flags;
        _M_flags = f;
        return old;
    }
    fmtflags setf(fmtflags f)
    {
        fmtflags old = _M_flags;
        _M_flags |= f;
        return old;
    }
    fmtflags setf(fmtflags f, fmtflags mask)
    {
        fmtflags old = _M_flags;
        _M_flags &= ~mask;
        _M_flags |= (f & mask);
        return old;
    }
    streamsize precision() const { return _M_precision; }
    streamsize precision(streamsize prec)
    {
        streamsize old = _M_precision;
        _M_precision = prec;
        return old;
    }
    streamsize width() const { return _M_width; }
    streamsize width(streamsize w)
    {
        streamsize old = _M_width;
        _M_width = w;
        return old;
    }
    const locale& _M_getloc() const { return _M_ios_locale; }
    locale getloc() const { return _M_ios_locale; }

    virtual ~ios_base();

    locale imbue(const locale& loc) throw();
    void register_callback(event_callback fn, int index);
    static int xalloc() throw();
    static bool sync_with_stdio(bool sync = true);

    long& iword(int ix)
    {
        _Words& word = (ix < _M_word_size) ? _M_word[ix] : _M_grow_words(ix, true);
        return word._M_iword;
    }
    void*& pword(int ix)
    {
        _Words& word = (ix < _M_word_size) ? _M_word[ix] : _M_grow_words(ix, false);
        return word._M_pword;
    }

    class Init {
    public:
        Init();
        ~Init();

        static _Atomic_word _S_refcount;
        static bool _S_synced_with_stdio;
    };

protected:
    ios_base() throw();

    void _M_call_callbacks(event ev) throw();
    void _M_dispose_callbacks() throw();
    _Words& _M_grow_words(int index, bool iword);
    void _M_init() throw();
};

template <class C> class basic_streambuf;
template <class C> streamsize __copy_streambufs_eof(basic_streambuf<C>* sbin, basic_streambuf<C>* sbout, bool& ineof);

template <class C> class basic_streambuf {
public:
    friend streamsize __copy_streambufs_eof<C>(basic_streambuf* sbin, basic_streambuf* sbout, bool& ineof);

    typedef C char_type;
    typedef char_traits<C> traits_type;
    typedef int int_type; // wint_t is 32 bits on the device as well
    typedef streampos pos_type;
    typedef streamoff off_type;

    char_type* _M_in_beg;   // +0x04
    char_type* _M_in_cur;   // +0x08
    char_type* _M_in_end;   // +0x0c
    char_type* _M_out_beg;  // +0x10
    char_type* _M_out_cur;  // +0x14
    char_type* _M_out_end;  // +0x18
    locale _M_buf_locale;   // +0x1c

    virtual ~basic_streambuf() {}

    locale pubimbue(const locale& loc);
    locale getloc() const { return _M_buf_locale; }
    basic_streambuf* pubsetbuf(char_type* s, streamsize n) { return this->setbuf(s, n); }
    pos_type pubseekoff(off_type off, ios_base::seekdir way, ios_base::openmode mode = ios_base::in | ios_base::out)
    {
        return this->seekoff(off, way, mode);
    }
    pos_type pubseekpos(pos_type sp, ios_base::openmode mode = ios_base::in | ios_base::out)
    {
        return this->seekpos(sp, mode);
    }
    int pubsync() { return this->sync(); }

    streamsize in_avail()
    {
        const streamsize ret = this->egptr() - this->gptr();
        return ret ? ret : this->showmanyc();
    }
    int_type snextc()
    {
        int_type ret = eof();
        if (!eq_int(this->sbumpc(), ret))
            ret = this->sgetc();
        return ret;
    }
    int_type sbumpc()
    {
        int_type ret;
        if (this->gptr() < this->egptr()) {
            ret = to_int(*this->gptr());
            this->gbump(1);
        } else
            ret = this->uflow();
        return ret;
    }
    int_type sgetc()
    {
        int_type ret;
        if (this->gptr() < this->egptr())
            ret = to_int(*this->gptr());
        else
            ret = this->underflow();
        return ret;
    }
    streamsize sgetn(char_type* s, streamsize n) { return this->xsgetn(s, n); }
    int_type sputbackc(char_type c)
    {
        int_type ret;
        const bool testpos = this->eback() < this->gptr();
        if (!testpos || !traits_type::eq(c, this->gptr()[-1]))
            ret = this->pbackfail(to_int(c));
        else {
            this->gbump(-1);
            ret = to_int(*this->gptr());
        }
        return ret;
    }
    int_type sungetc()
    {
        int_type ret;
        if (this->eback() < this->gptr()) {
            this->gbump(-1);
            ret = to_int(*this->gptr());
        } else
            ret = this->pbackfail(eof());
        return ret;
    }
    int_type sputc(char_type c)
    {
        int_type ret;
        if (this->pptr() < this->epptr()) {
            *this->pptr() = c;
            this->pbump(1);
            ret = to_int(c);
        } else
            ret = this->overflow(to_int(c));
        return ret;
    }
    streamsize sputn(const char_type* s, streamsize n) { return this->xsputn(s, n); }

    // char_traits int_type helpers (eof is -1 for both char types)
    static int_type eof() { return -1; }
    static int_type to_int(char_type c) { return sizeof(C) == 1 ? (int_type)(unsigned char)c : (int_type)c; }
    static bool eq_int(int_type a, int_type b) { return a == b; }

protected:
    basic_streambuf() :
        _M_in_beg(0), _M_in_cur(0), _M_in_end(0), _M_out_beg(0), _M_out_cur(0), _M_out_end(0),
        _M_buf_locale(locale())
    {
    }
    basic_streambuf(const basic_streambuf& sb) :
        _M_in_beg(sb._M_in_beg), _M_in_cur(sb._M_in_cur), _M_in_end(sb._M_in_end), _M_out_beg(sb._M_out_beg),
        _M_out_cur(sb._M_out_cur), _M_out_end(sb._M_out_cur), _M_buf_locale(sb._M_buf_locale)
    {
    }

    char_type* eback() const { return _M_in_beg; }
    char_type* gptr() const { return _M_in_cur; }
    char_type* egptr() const { return _M_in_end; }
    void gbump(int n) { _M_in_cur += n; }
    void setg(char_type* gbeg, char_type* gnext, char_type* gend)
    {
        _M_in_beg = gbeg;
        _M_in_cur = gnext;
        _M_in_end = gend;
    }
    char_type* pbase() const { return _M_out_beg; }
    char_type* pptr() const { return _M_out_cur; }
    char_type* epptr() const { return _M_out_end; }
    void pbump(int n) { _M_out_cur += n; }
    void setp(char_type* pbeg, char_type* pend)
    {
        _M_out_beg = _M_out_cur = pbeg;
        _M_out_end = pend;
    }

    virtual void imbue(const locale&) {}
    virtual basic_streambuf* setbuf(char_type*, streamsize) { return this; }
    virtual pos_type seekoff(off_type, ios_base::seekdir, ios_base::openmode = ios_base::in | ios_base::out)
    {
        return pos_type(off_type(-1));
    }
    virtual pos_type seekpos(pos_type, ios_base::openmode = ios_base::in | ios_base::out)
    {
        return pos_type(off_type(-1));
    }
    virtual int sync() { return 0; }
    virtual streamsize showmanyc() { return 0; }
    virtual streamsize xsgetn(char_type* s, streamsize n);
    virtual int_type underflow() { return eof(); }
    virtual int_type uflow()
    {
        int_type ret = eof();
        const bool testeof = eq_int(this->underflow(), ret);
        if (!testeof) {
            ret = to_int(*this->gptr());
            this->gbump(1);
        }
        return ret;
    }
    virtual int_type pbackfail(int_type = eof()) { return eof(); }
    virtual streamsize xsputn(const char_type* s, streamsize n);
    virtual int_type overflow(int_type = eof()) { return eof(); }
};

typedef basic_streambuf<char> streambuf;
typedef basic_streambuf<wchar_t> wstreambuf;

template <class C> class istreambuf_iterator {
public:
    typedef basic_streambuf<C> streambuf_type;
    typedef typename streambuf_type::int_type int_type;

    mutable streambuf_type* _M_sbuf; // +0x00
    mutable int_type _M_c;           // +0x04

    istreambuf_iterator() throw() : _M_sbuf(0), _M_c(streambuf_type::eof()) {}
    istreambuf_iterator(streambuf_type* s) throw() : _M_sbuf(s), _M_c(streambuf_type::eof()) {}

    // 003438c8; w 0035b10c
    C operator*() const { return (C)_M_get(); }
    istreambuf_iterator& operator++()
    {
        if (_M_sbuf) {
            _M_sbuf->sbumpc();
            _M_c = streambuf_type::eof();
        }
        return *this;
    }
    bool equal(const istreambuf_iterator& b) const { return _M_at_eof() == b._M_at_eof(); }

    int_type _M_get() const
    {
        const int_type eof = streambuf_type::eof();
        int_type ret = eof;
        if (_M_sbuf) {
            if (_M_c != eof)
                ret = _M_c;
            else if ((ret = _M_sbuf->sgetc()) != eof)
                _M_c = ret;
            else
                _M_sbuf = 0;
        }
        return ret;
    }
    bool _M_at_eof() const { return _M_get() == streambuf_type::eof(); }
};

template <class C> bool operator==(const istreambuf_iterator<C>& a, const istreambuf_iterator<C>& b)
{
    return a.equal(b);
}
template <class C> bool operator!=(const istreambuf_iterator<C>& a, const istreambuf_iterator<C>& b)
{
    return !a.equal(b);
}

template <class C> class ostreambuf_iterator {
public:
    typedef basic_streambuf<C> streambuf_type;

    streambuf_type* _M_sbuf; // +0x00
    bool _M_failed;          // +0x04

    ostreambuf_iterator(streambuf_type* s) throw() : _M_sbuf(s), _M_failed(!_M_sbuf) {}
    ostreambuf_iterator& operator=(C c)
    {
        if (!_M_failed && _M_sbuf->sputc(c) == streambuf_type::eof())
            _M_failed = true;
        return *this;
    }
    ostreambuf_iterator& operator*() { return *this; }
    ostreambuf_iterator& operator++(int) { return *this; }
    ostreambuf_iterator& operator++() { return *this; }
    bool failed() const throw() { return _M_failed; }
    ostreambuf_iterator& _M_put(const C* ws, streamsize len)
    {
        if (!_M_failed && _M_sbuf->sputn(ws, len) != len)
            _M_failed = true;
        return *this;
    }
};

} // namespace zamf_rt
