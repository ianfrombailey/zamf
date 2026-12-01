// gnustl <fstream> stream classes, instantiated for char and wchar_t (fstream-inst.cc, wfstream-inst.cc).
// Each comment has the char address and the wchar_t one.
#include "rt_fstream.h"

namespace zamf_rt {

// basic_ifstream

template <class C> basic_ifstream<C>::basic_ifstream() : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

template <class C> basic_ifstream<C>::basic_ifstream(const char* s, ios_base::openmode mode) : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

template <class C> basic_ifstream<C>::basic_ifstream(const string& s, ios_base::openmode mode) : __istream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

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

template <class C> void basic_ifstream<C>::close()
{
    if (!_M_filebuf.close())
        this->setstate(ios_base::failbit);
}

// basic_ofstream

template <class C> basic_ofstream<C>::basic_ofstream() : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

template <class C> basic_ofstream<C>::basic_ofstream(const char* s, ios_base::openmode mode) : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

template <class C> basic_ofstream<C>::basic_ofstream(const string& s, ios_base::openmode mode) : __ostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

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

template <class C> void basic_ofstream<C>::close()
{
    if (!_M_filebuf.close())
        this->setstate(ios_base::failbit);
}

// basic_fstream

template <class C> basic_fstream<C>::basic_fstream() : __iostream_type(), _M_filebuf()
{
    this->init(&_M_filebuf);
}

template <class C> basic_fstream<C>::basic_fstream(const char* s, ios_base::openmode mode) : __iostream_type(0), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

template <class C> basic_fstream<C>::basic_fstream(const string& s, ios_base::openmode mode) : __iostream_type(0), _M_filebuf()
{
    this->init(&_M_filebuf);
    this->open(s, mode);
}

template <class C> basic_fstream<C>::~basic_fstream() {}

template <class C> void basic_fstream<C>::open(const char* s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s, mode))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

template <class C> void basic_fstream<C>::open(const string& s, ios_base::openmode mode)
{
    if (!_M_filebuf.open(s.c_str(), mode))
        this->setstate(ios_base::failbit);
    else
        this->clear();
}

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
