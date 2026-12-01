// gnustl ios.cc and ios_locale.cc: ios_base.
#include "rt_ios.h"

#include <limits.h>

namespace zamf_rt {

// 003701bc
ios_base::ios_base() throw() :
    _M_precision(), _M_width(), _M_flags(), _M_exception(), _M_streambuf_state(), _M_callbacks(0), _M_word_zero(),
    _M_word_size(_S_local_word_size), _M_word(_M_local_word), _M_ios_locale()
{
    // basic_ios::init does the rest
}

// 00370494
ios_base::~ios_base()
{
    _M_call_callbacks(erase_event);
    _M_dispose_callbacks();
    if (_M_word != _M_local_word) {
        delete[] _M_word;
        _M_word = 0;
    }
}

// 00370258
void ios_base::register_callback(event_callback fn, int index)
{
    _Callback_list* cb = new _Callback_list;
    cb->_M_next = _M_callbacks;
    cb->_M_fn = fn;
    cb->_M_index = index;
    cb->_M_refcount = 0;
    _M_callbacks = cb;
}

// 00370288
ios_base::_Words& ios_base::_M_grow_words(int ix, bool iword)
{
    int newsize = _S_local_word_size;
    _Words* words = _M_local_word;
    if (ix > _S_local_word_size - 1) {
        if (ix < INT_MAX) {
            newsize = ix + 1;
            try {
                words = new _Words[newsize];
            } catch (const bad_alloc&) {
                _M_streambuf_state |= badbit;
                if (_M_streambuf_state & _M_exception)
                    __throw_ios_failure("ios_base::_M_grow_words allocation failed");
                if (iword)
                    _M_word_zero._M_iword = 0;
                else
                    _M_word_zero._M_pword = 0;
                return _M_word_zero;
            }
            for (int i = 0; i < _M_word_size; i++)
                words[i] = _M_word[i];
            if (_M_word && _M_word != _M_local_word) {
                delete[] _M_word;
                _M_word = 0;
            }
        } else {
            _M_streambuf_state |= badbit;
            if (_M_streambuf_state & _M_exception)
                __throw_ios_failure("ios_base::_M_grow_words is not valid");
            if (iword)
                _M_word_zero._M_iword = 0;
            else
                _M_word_zero._M_pword = 0;
            return _M_word_zero;
        }
    }
    _M_word = words;
    _M_word_size = newsize;
    return _M_word[ix];
}

// 003703f4 (catch 00370430, unexpected 0037043c)
void ios_base::_M_call_callbacks(event ev) throw()
{
    _Callback_list* p = _M_callbacks;
    while (p) {
        try {
            (*p->_M_fn)(ev, *this, p->_M_index);
        } catch (...) {
        }
        p = p->_M_next;
    }
}

// 0037044c
void ios_base::_M_dispose_callbacks() throw()
{
    _Callback_list* p = _M_callbacks;
    while (p && __sync_fetch_and_add_4(&p->_M_refcount, -1) == 0) {
        _Callback_list* next = p->_M_next;
        delete p;
        p = next;
    }
    _M_callbacks = 0;
}

// 00370510
void ios_base::_M_init() throw()
{
    _M_precision = 6;
    _M_width = 0;
    _M_flags = skipws | dec;
    _M_ios_locale = locale();
}

// 00370554
locale ios_base::imbue(const locale& loc) throw()
{
    locale old = _M_ios_locale;
    _M_ios_locale = loc;
    _M_call_callbacks(imbue_event);
    return old;
}

} // namespace zamf_rt
