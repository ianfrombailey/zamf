// gnustl basic_ios.h / basic_ios.tcc, instantiated for char and wchar_t (ios-inst.cc, wios-inst.cc).
// each member comment has the char address and the wchar_t one.
#include "rt_streams.h"

namespace zamf_rt {

// 0033c5d4; w 0033ccac
template <class C> void basic_ios<C>::clear(iostate state)
{
    if (this->rdbuf())
        _M_streambuf_state = state;
    else
        _M_streambuf_state = state | badbit;
    if (this->exceptions() & this->rdstate())
        __throw_ios_failure("basic_ios::clear");
}

// 0033c618; w 0033ccf0 (called from a catch block, rethrows the current exception)
template <class C> void basic_ios<C>::_M_setstate(iostate state)
{
    _M_streambuf_state |= state;
    if (this->exceptions() & state)
        throw;
}

// 0033c648; w 0033cd20
template <class C> bool basic_ios<C>::eof() const
{
    return (this->rdstate() & eofbit) != 0;
}

// 0033c65c; w 0033cd34
template <class C> bool basic_ios<C>::fail() const
{
    return (this->rdstate() & (badbit | failbit)) != 0;
}

// 0033c670; w 0033cd48
template <class C> bool basic_ios<C>::bad() const
{
    return (this->rdstate() & badbit) != 0;
}

// 0033cc90 (wchar_t one not counted)
template <class C> bool basic_ios<C>::operator!() const
{
    return this->fail();
}

// 0033c6b0; w 0033cd88
template <class C> basic_streambuf<C>* basic_ios<C>::rdbuf(streambuf_type* sb)
{
    streambuf_type* old = _M_streambuf;
    _M_streambuf = sb;
    this->clear();
    return old;
}

// 0033c6cc; w 0033cda4 (fill, fill(c), narrow, widen and the default ctor share one counted range)
template <class C> C basic_ios<C>::fill() const
{
    if (!_M_fill_init) {
        _M_fill = this->widen(' ');
        _M_fill_init = true;
    }
    return _M_fill;
}

// 0033c730
template <class C> C basic_ios<C>::fill(char_type ch)
{
    char_type old = this->fill();
    _M_fill = ch;
    return old;
}

// 0033c7a4
template <class C> char basic_ios<C>::narrow(char_type c, char dfault) const
{
    return __check_facet(_M_ctype).narrow(c, dfault);
}

// 0033c7e8
template <class C> C basic_ios<C>::widen(char c) const
{
    return __check_facet(_M_ctype).widen(c);
}

// 0033c838
template <class C>
basic_ios<C>::basic_ios() :
    ios_base(), _M_tie(0), _M_fill(char_type()), _M_fill_init(false), _M_streambuf(0), _M_ctype(0), _M_num_put(0),
    _M_num_get(0)
{
}

// 0033c938 (+ landing pad 0033c98c); w 0033cf8c (+ 0033cfe0)
template <class C>
basic_ios<C>::basic_ios(streambuf_type* sb) :
    ios_base(), _M_tie(0), _M_fill(char_type()), _M_fill_init(false), _M_streambuf(0), _M_ctype(0), _M_num_put(0),
    _M_num_get(0)
{
    this->init(sb);
}

// 0033c880; w 0033ced4
template <class C> void basic_ios<C>::_M_cache_locale(const locale& loc)
{
    if (has_facet<__ctype_type>(loc))
        _M_ctype = &use_facet<__ctype_type>(loc);
    else
        _M_ctype = 0;
    if (has_facet<__num_put_type>(loc))
        _M_num_put = &use_facet<__num_put_type>(loc);
    else
        _M_num_put = 0;
    if (has_facet<__num_get_type>(loc))
        _M_num_get = &use_facet<__num_get_type>(loc);
    else
        _M_num_get = 0;
}

// 0033c8f0; w 0033cf44
template <class C> void basic_ios<C>::init(streambuf_type* sb)
{
    ios_base::_M_init();
    _M_cache_locale(_M_ios_locale);
    _M_fill = char_type();
    _M_fill_init = false;
    _M_tie = 0;
    _M_exception = goodbit;
    _M_streambuf = sb;
    _M_streambuf_state = sb ? goodbit : badbit;
}

// 0033c99c (+ landing pad 0033ca2c); w 0033cff0 (+ 0033d080)
template <class C> locale basic_ios<C>::imbue(const locale& loc)
{
    locale old(this->getloc());
    ios_base::imbue(loc);
    _M_cache_locale(loc);
    if (this->rdbuf() != 0)
        this->rdbuf()->pubimbue(loc);
    return old;
}

// 0033ca44; w 0033d098
template <class C> basic_ios<C>& basic_ios<C>::copyfmt(const basic_ios& rhs)
{
    if (this != &rhs) {
        _Words* words = (rhs._M_word_size <= _S_local_word_size) ? _M_local_word : new _Words[rhs._M_word_size];

        _Callback_list* cb = rhs._M_callbacks;
        if (cb)
            __sync_fetch_and_add_4(&cb->_M_refcount, 1);
        _M_call_callbacks(erase_event);
        if (_M_word != _M_local_word) {
            delete[] _M_word;
            _M_word = 0;
        }
        _M_dispose_callbacks();

        _M_callbacks = cb;
        for (int i = 0; i < rhs._M_word_size; ++i)
            words[i] = rhs._M_word[i];
        _M_word = words;
        _M_word_size = rhs._M_word_size;

        this->flags(rhs.flags());
        this->width(rhs.width());
        this->precision(rhs.precision());
        this->tie(rhs.tie());
        this->fill(rhs.fill());
        _M_ios_locale = rhs.getloc();
        _M_cache_locale(_M_ios_locale);

        _M_call_callbacks(copyfmt_event);

        this->exceptions(rhs.exceptions());
    }
    return *this;
}

template class basic_ios<char>;
template class basic_ios<wchar_t>;

} // namespace zamf_rt
