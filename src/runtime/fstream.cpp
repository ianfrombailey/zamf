// gnustl <fstream> stream classes, instantiated for char and wchar_t (fstream-inst.cc, wfstream-inst.cc).
// Each comment has the char address and the wchar_t one.
#include "rt_fstream.h"

namespace zamf_rt {

// basic_ifstream

// 00338034 / 0033ae1c (complete), pads 003380c4 003380fc / 0033aeac 0033aee4
template <class C> basic_ifstream<C>::basic_ifstream() : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

// 003381f8 / 0033afe0 (complete), pads 003382d8 00338310 / 0033b0c0 0033b0f8
template <class C> basic_ifstream<C>::basic_ifstream(const char* s, ios_base::openmode mode) : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

// 0033840c / 0033b1f4 (complete), pads 003384ec 00338524 / 0033b2d4 0033b30c
template <class C> basic_ifstream<C>::basic_ifstream(const string& s, ios_base::openmode mode) : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

// char deleting 0033792c (virtual thunk 0033791c), pad 003379c8
template <class C> basic_ifstream<C>::~basic_ifstream() {}

template <class C> void basic_ifstream<C>::open(const char* s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s, mode | ios_base::in))
        this->setstate(ios_base::failbit);
    else
        // lwg 409
        this->clear();
}

template <class C> void basic_ifstream<C>::open(const string& s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s.c_str(), mode | ios_base::in))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

// 003386a4 / 0033b48c
template <class C> void basic_ifstream<C>::close()
{
    if (!_M_filebuf.close())
        this->setstate(ios_base::failbit);
}

// basic_ofstream

// 003386d8 / 0033b4c0 (base), pad 00338740 / 0033b528
// 00338764 / 0033b54c (complete), pads 003387f0 00338820 / 0033b5d8 0033b608
template <class C> basic_ofstream<C>::basic_ofstream() : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

// 0033890c / 0033b6f4 (complete), pads 003389e8 00338a18 / 0033b7d0 0033b800
template <class C> basic_ofstream<C>::basic_ofstream(const char* s, ios_base::openmode mode) : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

// 00338b04 / 0033b8ec (complete), pads 00338be0 00338c10 / 0033b9c8 0033b9f8
template <class C> basic_ofstream<C>::basic_ofstream(const string& s, ios_base::openmode mode) : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

// wchar_t complete 0033a714 (virtual thunk 0033a704), pad 0033a7a0
template <class C> basic_ofstream<C>::~basic_ofstream() {}

template <class C> void basic_ofstream<C>::open(const char* s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s, mode | ios_base::out))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

template <class C> void basic_ofstream<C>::open(const string& s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s.c_str(), mode | ios_base::out))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

// 00338d80 / 0033bb68
template <class C> void basic_ofstream<C>::close()
{
    if (!_M_filebuf.close())
        this->setstate(ios_base::failbit);
}

// basic_fstream

// 00338db4 / 0033bb9c (base), pad 00338e70 / 0033bc58
// 00338eac / 0033bc94 (complete), pads 00338f68 00338f94 00338f98 / 0033bd50 0033bd7c 0033bd80
template <class C> basic_fstream<C>::basic_fstream() : __iostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

// 00339118 / 0033bf00 (complete), pads 00339224 00339250 00339254 / 0033c00c 0033c038 0033c03c
template <class C> basic_fstream<C>::basic_fstream(const char* s, ios_base::openmode mode) : __iostream_type(0), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

// 003393d4 / 0033c1bc (complete), pads 003394e0 0033950c 00339510 / 0033c2c8 0033c2f4 0033c2f8
template <class C> basic_fstream<C>::basic_fstream(const string& s, ios_base::openmode mode) : __iostream_type(0), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

template <class C> basic_fstream<C>::~basic_fstream() {}

// 00339648 / 0033c430
template <class C> void basic_fstream<C>::open(const char* s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s, mode))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

// 00339690 / 0033c478
template <class C> void basic_fstream<C>::open(const string& s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s.c_str(), mode))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

// 003396dc / 0033c4c4
template <class C> void basic_fstream<C>::close()
{
    if (!_M_filebuf.close())
        this->setstate(ios_base::failbit);
}

template class basic_ifstream<char>;
template class basic_ofstream<char>;
template class basic_fstream<char>;
template class basic_ifstream<wchar_t>;
template class basic_ofstream<wchar_t>;
template class basic_fstream<wchar_t>;

} // namespace zamf_rt
