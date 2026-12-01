// gnustl (gcc 4.6) fstream.tcc: basic_filebuf, and ext/stdio_filebuf.h, instantiated for char and wchar_t.
#include "rt_filebuf.h"
#include "rt_eh.h"

#include <alloca.h>
#include <string.h>

namespace zamf_rt {

template <class F> static inline const F& __check_facet(const F* f)
{
    if (!f)
        __throw_bad_cast();
    return *f;
}

// 0033764c (char), 0033a434 (wchar_t): only when neither allocated nor given through setbuf.
template <class C> void basic_filebuf<C>::_M_allocate_internal_buffer()
{
    if (!_M_buf_allocated && !_M_buf) {
        _M_buf = new char_type[_M_buf_size];
        _M_buf_allocated = true;
    }
}

// 00336b10 (char)
template <class C> void basic_filebuf<C>::_M_destroy_internal_buffer() throw()
{
    if (_M_buf_allocated) {
        delete[] _M_buf;
        _M_buf = 0;
        _M_buf_allocated = false;
    }
    delete[] _M_ext_buf;
    _M_ext_buf = 0;
    _M_ext_buf_size = 0;
    _M_ext_next = 0;
    _M_ext_end = 0;
}

// 003369dc (char), 00339794 (wchar_t)
template <class C>
basic_filebuf<C>::basic_filebuf() :
    __streambuf_type(), _M_lock(), _M_file(&_M_lock), _M_mode(ios_base::openmode(0)), _M_state_beg(),
    _M_state_cur(), _M_state_last(), _M_buf(0), _M_buf_size(BUFSIZ), _M_buf_allocated(false), _M_reading(false),
    _M_writing(false), _M_pback(), _M_pback_cur_save(0), _M_pback_end_save(0), _M_pback_init(false), _M_codecvt(0),
    _M_ext_buf(0), _M_ext_buf_size(0), _M_ext_next(0), _M_ext_end(0)
{
    if (has_facet<__codecvt_type>(this->_M_buf_locale))
        _M_codecvt = &use_facet<__codecvt_type>(this->_M_buf_locale);
}

// 003377c4 (char), 0033a5ac (wchar_t)
template <class C> basic_filebuf<C>::~basic_filebuf()
{
    this->close();
}

// 00337828 (char), 0033a610 (wchar_t): ate seeks to the end and closes again if that fails.
template <class C> typename basic_filebuf<C>::__filebuf_type* basic_filebuf<C>::open(const char* s,
    ios_base::openmode mode)
{
    __filebuf_type* ret = 0;
    if (!this->is_open()) {
        _M_file.open(s, mode);
        if (this->is_open()) {
            _M_allocate_internal_buffer();
            _M_mode = mode;

            // 'uncommitted'
            _M_reading = false;
            _M_writing = false;
            _M_set_buffer(-1);

            _M_state_last = _M_state_cur = _M_state_beg;

            // 27.8.1.3,4
            if ((mode & ios_base::ate) && this->seekoff(0, ios_base::end, mode) == pos_type(off_type(-1)))
                this->close();
            else
                ret = this;
        }
    }
    return ret;
}

// 003376cc (char), 0033a4b4 (wchar_t): the buffers and state are reset whatever happens.
template <class C> typename basic_filebuf<C>::__filebuf_type* basic_filebuf<C>::close()
{
    if (!this->is_open())
        return 0;

    bool testfail = false;
    {
        struct close_sentry {
            basic_filebuf* fb;
            close_sentry(basic_filebuf* fbi) : fb(fbi) {}
            ~close_sentry()
            {
                fb->_M_mode = ios_base::openmode(0);
                fb->_M_pback_init = false;
                fb->_M_destroy_internal_buffer();
                fb->_M_reading = false;
                fb->_M_writing = false;
                fb->_M_set_buffer(-1);
                fb->_M_state_last = fb->_M_state_cur = fb->_M_state_beg;
            }
        } cs(this);

        try {
            if (!_M_terminate_output())
                testfail = true;
        } catch (__cxxabiv1::__forced_unwind&) {
            _M_file.close();
            throw;
        } catch (...) {
            testfail = true;
        }
    }

    if (!_M_file.close())
        testfail = true;

    if (testfail)
        return 0;
    return this;
}

// 00335560: the buffered characters plus what the file can give without blocking.
template <class C> streamsize basic_filebuf<C>::showmanyc()
{
    streamsize ret = -1;
    const bool testin = _M_mode & ios_base::in;
    if (testin && this->is_open()) {
        ret = this->egptr() - this->gptr();
        if (__check_facet(_M_codecvt).encoding() >= 0)
            ret += _M_file.showmanyc() / _M_codecvt->max_length();
    }
    return ret;
}

// 00335fb8: refills the get area, reading and converting from the file.
template <class C> typename basic_filebuf<C>::int_type basic_filebuf<C>::underflow()
{
    int_type ret = __streambuf_type::eof();
    const bool testin = _M_mode & ios_base::in;
    if (testin) {
        if (_M_writing) {
            if (overflow() == __streambuf_type::eof())
                return ret;
            _M_set_buffer(-1);
            _M_writing = false;
        }
        // back to the normal buffers first
        _M_destroy_pback();

        if (this->gptr() < this->egptr())
            return this->to_int(*this->gptr());

        const size_t buflen = _M_buf_size > 1 ? _M_buf_size - 1 : 1;

        bool got_eof = false;
        // internal characters produced
        streamsize ilen = 0;
        codecvt_base::result r = codecvt_base::ok;
        if (__check_facet(_M_codecvt).always_noconv()) {
            ilen = _M_file.xsgetn(reinterpret_cast<char*>(this->eback()), buflen);
            if (ilen == 0)
                got_eof = true;
        } else {
            // the worst case number of external bytes
            const int enc = _M_codecvt->encoding();
            streamsize blen;
            streamsize rlen;
            if (enc > 0)
                blen = rlen = buflen * enc;
            else {
                blen = buflen + _M_codecvt->max_length() - 1;
                rlen = buflen;
            }
            const streamsize remainder = _M_ext_end - _M_ext_next;
            rlen = rlen > remainder ? rlen - remainder : 0;

            // after an imbue while reading, convert what is already there first
            if (_M_reading && this->egptr() == this->eback() && remainder)
                rlen = 0;

            // the unconverted bytes move to the front of a big enough buffer
            if (_M_ext_buf_size < blen) {
                char* buf = new char[blen];
                if (remainder)
                    memcpy(buf, _M_ext_next, remainder);

                delete[] _M_ext_buf;
                _M_ext_buf = buf;
                _M_ext_buf_size = blen;
            } else if (remainder)
                memmove(_M_ext_buf, _M_ext_next, remainder);

            _M_ext_next = _M_ext_buf;
            _M_ext_end = _M_ext_buf + remainder;
            _M_state_last = _M_state_cur;

            do {
                if (rlen > 0) {
                    // a bogus max_length gets caught here
                    if (_M_ext_end - _M_ext_buf + rlen > _M_ext_buf_size)
                        __throw_ios_failure("basic_filebuf::underflow codecvt::max_length() is not valid");
                    streamsize elen = _M_file.xsgetn(_M_ext_end, rlen);
                    if (elen == 0)
                        got_eof = true;
                    else if (elen == -1)
                        break;
                    _M_ext_end += elen;
                }

                char_type* iend = this->eback();
                if (_M_ext_next < _M_ext_end)
                    r = _M_codecvt->in(_M_state_cur, _M_ext_next, _M_ext_end, _M_ext_next, this->eback(),
                        this->eback() + buflen, iend);
                if (r == codecvt_base::noconv) {
                    size_t avail = _M_ext_end - _M_ext_buf;
                    ilen = avail < buflen ? avail : buflen;
                    traits_type::copy(this->eback(), reinterpret_cast<char_type*>(_M_ext_buf), ilen);
                    _M_ext_next = _M_ext_buf + ilen;
                } else
                    ilen = iend - this->eback();

                // an error with characters produced is fine (mixed encodings)
                if (r == codecvt_base::error)
                    break;

                rlen = 1;
            } while (ilen == 0 && !got_eof);
        }

        if (ilen > 0) {
            _M_set_buffer(ilen);
            _M_reading = true;
            ret = this->to_int(*this->gptr());
        } else if (got_eof) {
            // 'uncommitted' at the end, so a write may follow without a seek
            _M_set_buffer(-1);
            _M_reading = false;
            // an incomplete character at the end of the file
            if (r == codecvt_base::partial)
                __throw_ios_failure("basic_filebuf::underflow incomplete character in file");
        } else if (r == codecvt_base::error)
            __throw_ios_failure("basic_filebuf::underflow invalid byte sequence in file");
        else
            __throw_ios_failure("basic_filebuf::underflow error reading the file");
    }
    return ret;
}

// 00335704 (char)
template <class C> typename basic_filebuf<C>::int_type basic_filebuf<C>::pbackfail(int_type i)
{
    int_type ret = __streambuf_type::eof();
    const bool testin = _M_mode & ios_base::in;
    if (testin) {
        if (_M_writing) {
            if (overflow() == __streambuf_type::eof())
                return ret;
            _M_set_buffer(-1);
            _M_writing = false;
        }
        // only one character fits the pback buffer (libstdc++/9761)
        const bool testpb = _M_pback_init;
        const bool testeof = i == ret;
        int_type tmp;
        if (this->eback() < this->gptr()) {
            this->gbump(-1);
            tmp = this->to_int(*this->gptr());
        } else if (this->seekoff(-1, ios_base::cur) != pos_type(off_type(-1))) {
            tmp = this->underflow();
            if (tmp == ret)
                return ret;
        } else {
            // the seek may fail at the start of the file (libstdc++/9439)
            return ret;
        }

        if (!testeof && i == tmp)
            ret = i;
        else if (testeof)
            ret = i == __streambuf_type::eof() ? 0 : i;
        else if (!testpb) {
            _M_create_pback();
            _M_reading = true;
            *this->gptr() = static_cast<char_type>(i);
            ret = i;
        }
    }
    return ret;
}

// 00337444 (char): a read buffer goes back to the file position first.
template <class C> typename basic_filebuf<C>::int_type basic_filebuf<C>::overflow(int_type c)
{
    int_type ret = __streambuf_type::eof();
    const bool testeof = c == ret;
    const bool testout = _M_mode & ios_base::out;
    if (testout) {
        if (_M_reading) {
            _M_destroy_pback();
            const int gptr_off = _M_get_ext_pos(_M_state_last);
            if (_M_seek(gptr_off, ios_base::cur, _M_state_last) == pos_type(off_type(-1)))
                return ret;
        }
        if (this->pbase() < this->pptr()) {
            if (!testeof) {
                *this->pptr() = static_cast<char_type>(c);
                this->pbump(1);
            }

            // the pending output, converted and written
            if (_M_convert_to_external(this->pbase(), this->pptr() - this->pbase())) {
                _M_set_buffer(0);
                ret = testeof ? 0 : c;
            }
        } else if (_M_buf_size > 1) {
            // 'uncommitted': start writing with c in the buffer
            _M_set_buffer(0);
            _M_writing = true;
            if (!testeof) {
                *this->pptr() = static_cast<char_type>(c);
                this->pbump(1);
            }
            ret = testeof ? 0 : c;
        } else {
            // unbuffered
            char_type conv = static_cast<char_type>(c);
            if (testeof || _M_convert_to_external(&conv, 1)) {
                _M_writing = true;
                ret = testeof ? 0 : c;
            }
        }
    }
    return ret;
}

// 00336b68 (char): true when everything was written; a partial conversion is tried once more.
template <class C> bool basic_filebuf<C>::_M_convert_to_external(C* ibuf, streamsize ilen)
{
    streamsize elen;
    streamsize plen;
    if (__check_facet(_M_codecvt).always_noconv()) {
        elen = _M_file.xsputn(reinterpret_cast<char*>(ibuf), ilen);
        plen = ilen;
    } else {
        // the worst case number of external bytes
        streamsize blen = ilen * _M_codecvt->max_length();
        char* buf = static_cast<char*>(alloca(blen));

        char* bend;
        const char_type* iend;
        codecvt_base::result r;
        r = _M_codecvt->out(_M_state_cur, ibuf, ibuf + ilen, iend, buf, buf + blen, bend);

        if (r == codecvt_base::ok || r == codecvt_base::partial)
            blen = bend - buf;
        else if (r == codecvt_base::noconv) {
            buf = reinterpret_cast<char*>(ibuf);
            blen = ilen;
        } else
            __throw_ios_failure("basic_filebuf::_M_convert_to_external conversion error");

        elen = _M_file.xsputn(buf, blen);
        plen = blen;

        if (r == codecvt_base::partial && elen == plen) {
            const char_type* iresume = iend;
            streamsize rlen = this->pptr() - iend;
            r = _M_codecvt->out(_M_state_cur, iresume, iresume + rlen, iend, buf, buf + blen, bend);
            if (r != codecvt_base::error) {
                rlen = bend - buf;
                elen = _M_file.xsputn(buf, rlen);
                plen = rlen;
            } else
                __throw_ios_failure("basic_filebuf::_M_convert_to_external conversion error");
        }
    }
    return elen == plen;
}

// 00335860 (char), 00335c20 (wchar_t): a large read without conversion goes straight to the file.
template <class C> streamsize basic_filebuf<C>::xsgetn(C* s, streamsize n)
{
    streamsize ret = 0;
    if (_M_pback_init) {
        if (n > 0 && this->gptr() == this->eback()) {
            *s++ = *this->gptr();
            this->gbump(1);
            ret = 1;
            --n;
        }
        _M_destroy_pback();
    } else if (_M_writing) {
        if (overflow() == __streambuf_type::eof())
            return ret;
        _M_set_buffer(-1);
        _M_writing = false;
    }

    const bool testin = _M_mode & ios_base::in;
    const streamsize buflen = _M_buf_size > 1 ? _M_buf_size - 1 : 1;

    if (n > buflen && __check_facet(_M_codecvt).always_noconv() && testin) {
        // what the buffer holds first
        const streamsize avail = this->egptr() - this->gptr();
        if (avail != 0) {
            traits_type::copy(s, this->gptr(), avail);
            s += avail;
            this->setg(this->eback(), this->gptr() + avail, this->egptr());
            ret += avail;
            n -= avail;
        }

        // short reads are common with pipes
        streamsize len;
        for (;;) {
            len = _M_file.xsgetn(reinterpret_cast<char*>(s), n);
            if (len == -1)
                __throw_ios_failure("basic_filebuf::xsgetn error reading the file");
            if (len == 0)
                break;

            n -= len;
            ret += len;
            if (n == 0)
                break;

            s += len;
        }

        if (n == 0) {
            _M_set_buffer(0);
            _M_reading = true;
        } else if (len == 0) {
            // 'uncommitted' at the end of the file
            _M_set_buffer(-1);
            _M_reading = false;
        }
    } else
        ret += __streambuf_type::xsgetn(s, n);

    return ret;
}

// 00335e84 (char): a large write without conversion goes to the file with the buffer in one call.
template <class C> streamsize basic_filebuf<C>::xsputn(const C* s, streamsize n)
{
    streamsize ret = 0;
    const bool testout = _M_mode & ios_base::out;
    if (__check_facet(_M_codecvt).always_noconv() && testout && !_M_reading) {
        const streamsize chunk = 1 << 10;
        streamsize bufavail = this->epptr() - this->pptr();

        // 'uncommitted' is not unbuffered
        if (!_M_writing && _M_buf_size > 1)
            bufavail = _M_buf_size - 1;

        const streamsize limit = chunk < bufavail ? chunk : bufavail;
        if (n >= limit) {
            const streamsize buffill = this->pptr() - this->pbase();
            const char* buf = reinterpret_cast<const char*>(this->pbase());
            ret = _M_file.xsputn_2(buf, buffill, reinterpret_cast<const char*>(s), n);
            if (ret == buffill + n) {
                _M_set_buffer(0);
                _M_writing = true;
            }
            if (ret > buffill)
                ret -= buffill;
            else
                ret = 0;
        } else
            ret = __streambuf_type::xsputn(s, n);
    } else
        ret = __streambuf_type::xsputn(s, n);
    return ret;
}

// 003354c8 (char), 00335514 (wchar_t): only before open; (0, 0) means unbuffered.
template <class C> typename basic_filebuf<C>::__streambuf_type* basic_filebuf<C>::setbuf(char_type* s, streamsize n)
{
    if (!this->is_open()) {
        if (s == 0 && n == 0)
            _M_buf_size = 1;
        else if (s && n > 0) {
            // n - 1 positions for the get and put areas, one for the overflow character
            _M_buf = s;
            _M_buf_size = n;
        }
    }
    return this;
}

// 00337208 (char): a fixed width encoding is needed for a nonzero offset; tellg / tellp move nothing.
template <class C>
typename basic_filebuf<C>::pos_type basic_filebuf<C>::seekoff(off_type off, ios_base::seekdir way, ios_base::openmode)
{
    int width = 0;
    if (_M_codecvt)
        width = _M_codecvt->encoding();
    if (width < 0)
        width = 0;

    pos_type ret = pos_type(off_type(-1));
    const bool testfail = off != 0 && width <= 0;
    if (this->is_open() && !testfail) {
        bool no_movement = way == ios_base::cur && off == 0 && (!_M_writing || _M_codecvt->always_noconv());

        if (!no_movement)
            _M_destroy_pback();

        // the initial state is right after output (unshift) and at the end of the file
        __state_type state = _M_state_beg;
        off_type computed_off = off * width;
        if (_M_reading && way == ios_base::cur) {
            state = _M_state_last;
            computed_off += _M_get_ext_pos(state);
        }
        if (!no_movement)
            ret = _M_seek(computed_off, way, state);
        else {
            if (_M_writing)
                computed_off = this->pptr() - this->pbase();

            off_type file_off = _M_file.seekoff(0, ios_base::cur);
            if (file_off != off_type(-1)) {
                ret = file_off + computed_off;
                ret.state(state);
            }
        }
    }
    return ret;
}

// 00337148 (char)
template <class C>
typename basic_filebuf<C>::pos_type basic_filebuf<C>::seekpos(pos_type pos, ios_base::openmode)
{
    pos_type ret = pos_type(off_type(-1));
    if (this->is_open()) {
        _M_destroy_pback();
        ret = _M_seek(off_type(pos), ios_base::beg, pos.state());
    }
    return ret;
}

// 00337088 (char)
template <class C>
typename basic_filebuf<C>::pos_type basic_filebuf<C>::_M_seek(off_type off, ios_base::seekdir way, __state_type state)
{
    pos_type ret = pos_type(off_type(-1));
    if (_M_terminate_output()) {
        off_type file_off = _M_file.seekoff(off, way);
        if (file_off != off_type(-1)) {
            _M_reading = false;
            _M_writing = false;
            _M_ext_next = _M_ext_end = _M_ext_buf;
            _M_set_buffer(-1);
            _M_state_cur = state;
            ret = file_off;
            ret.state(_M_state_cur);
        }
    }
    return ret;
}

// 00336ce8 (char): the external offset (<= 0) of gptr from the end of what was read.
template <class C> int basic_filebuf<C>::_M_get_ext_pos(__state_type& state)
{
    if (_M_codecvt->always_noconv())
        return this->gptr() - this->egptr();
    // the external position of gptr
    const int gptr_off = _M_codecvt->length(state, _M_ext_buf, _M_ext_next, this->gptr() - this->eback());
    return _M_ext_buf + gptr_off - _M_ext_end;
}

// 00336d60 (char): flushes, then writes the unshift sequence.
template <class C> bool basic_filebuf<C>::_M_terminate_output()
{
    bool testvalid = true;
    if (this->pbase() < this->pptr()) {
        const int_type tmp = this->overflow();
        if (tmp == __streambuf_type::eof())
            testvalid = false;
    }

    if (_M_writing && !__check_facet(_M_codecvt).always_noconv() && testvalid) {
        // codecvt gives no length for the unshift sequence: 128 is arbitrary
        const size_t blen = 128;
        char buf[blen];
        codecvt_base::result r;
        streamsize ilen = 0;

        do {
            char* next;
            r = _M_codecvt->unshift(_M_state_cur, buf, buf + blen, next);
            if (r == codecvt_base::error)
                testvalid = false;
            else if (r == codecvt_base::ok || r == codecvt_base::partial) {
                ilen = next - buf;
                if (ilen > 0) {
                    const streamsize elen = _M_file.xsputn(buf, ilen);
                    if (elen != ilen)
                        testvalid = false;
                }
            }
        } while (r == codecvt_base::partial && ilen > 0 && testvalid);

        if (testvalid) {
            // the standard wants this second overflow
            const int_type tmp = this->overflow();
            if (tmp == __streambuf_type::eof())
                testvalid = false;
        }
    }
    return testvalid;
}

// 00335694 (char), 003356cc (wchar_t)
template <class C> int basic_filebuf<C>::sync()
{
    int ret = 0;
    if (this->pbase() < this->pptr()) {
        const int_type tmp = this->overflow();
        if (tmp == __streambuf_type::eof())
            ret = -1;
    }
    return ret;
}

// 00336ea4 (char): a new codecvt while reading converts what is buffered first.
template <class C> void basic_filebuf<C>::imbue(const locale& loc)
{
    bool testvalid = true;

    const __codecvt_type* codecvt_tmp = 0;
    if (has_facet<__codecvt_type>(loc))
        codecvt_tmp = &use_facet<__codecvt_type>(loc);

    if (this->is_open()) {
        // a state dependent encoding only at the start
        if ((_M_reading || _M_writing) && __check_facet(_M_codecvt).encoding() == -1)
            testvalid = false;
        else {
            if (_M_reading) {
                if (__check_facet(_M_codecvt).always_noconv()) {
                    if (codecvt_tmp && !__check_facet(codecvt_tmp).always_noconv())
                        testvalid = this->seekoff(0, ios_base::cur, _M_mode) != pos_type(off_type(-1));
                } else {
                    // the external position of gptr
                    _M_ext_next = _M_ext_buf +
                        _M_codecvt->length(_M_state_last, _M_ext_buf, _M_ext_next, this->gptr() - this->eback());
                    const streamsize remainder = _M_ext_end - _M_ext_next;
                    if (remainder)
                        memmove(_M_ext_buf, _M_ext_next, remainder);

                    _M_ext_next = _M_ext_buf;
                    _M_ext_end = _M_ext_buf + remainder;
                    _M_set_buffer(-1);
                    _M_state_last = _M_state_cur = _M_state_beg;
                }
            } else if (_M_writing && (testvalid = _M_terminate_output()))
                _M_set_buffer(-1);
        }
    }

    if (testvalid)
        _M_codecvt = codecvt_tmp;
    else
        _M_codecvt = 0;
}

namespace __gnu_cxx {

// 00335170 (char), 00335370 (wchar_t)
template <class C> stdio_filebuf<C>::stdio_filebuf(int fd, ios_base::openmode mode, size_t size)
{
    this->_M_file.sys_open(fd, mode);
    if (this->is_open()) {
        this->_M_mode = mode;
        this->_M_buf_size = size;
        this->_M_allocate_internal_buffer();
        this->_M_reading = false;
        this->_M_writing = false;
        this->_M_set_buffer(-1);
    }
}

// 00335214 (char), 00335414 (wchar_t)
template <class C> stdio_filebuf<C>::stdio_filebuf(FILE* f, ios_base::openmode mode, size_t size)
{
    this->_M_file.sys_open(f, mode);
    if (this->is_open()) {
        this->_M_mode = mode;
        this->_M_buf_size = size;
        this->_M_allocate_internal_buffer();
        this->_M_reading = false;
        this->_M_writing = false;
        this->_M_set_buffer(-1);
    }
}

// 00335048 (char), 00334fc8 (wchar_t); deleting 003350ac / 0033502c
template <class C> stdio_filebuf<C>::~stdio_filebuf()
{
}

template class stdio_filebuf<char>;
template class stdio_filebuf<wchar_t>;

} // namespace __gnu_cxx

template class basic_filebuf<char>;
template class basic_filebuf<wchar_t>;

} // namespace zamf_rt
