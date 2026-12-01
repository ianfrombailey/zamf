// gnustl basic_file_stdio.cc: __basic_file<char> on top of FILE and the fd under it.
#include "rt_basic_file.h"

#include <errno.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace zamf_rt {

// 00373590 __gnu_internal::fopen_mode
static const char* fopen_mode(ios_base::openmode mode)
{
    enum { in = ios_base::in, out = ios_base::out, trunc = ios_base::trunc, app = ios_base::app,
           binary = ios_base::binary };

    // DR 596: "a+" and "a+b" included
    switch (mode & (in | out | trunc | app | binary)) {
    case (out): return "w";
    case (out | app): return "a";
    case (app): return "a";
    case (out | trunc): return "w";
    case (in): return "r";
    case (in | out): return "r+";
    case (in | out | trunc): return "w+";
    case (in | out | app): return "a+";
    case (in | app): return "a+";

    case (out | binary): return "wb";
    case (out | app | binary): return "ab";
    case (app | binary): return "ab";
    case (out | trunc | binary): return "wb";
    case (in | binary): return "rb";
    case (in | out | binary): return "r+b";
    case (in | out | trunc | binary): return "w+b";
    case (in | out | app | binary): return "a+b";
    case (in | app | binary): return "a+b";

    default: return 0;
    }
}

// 0037379c __gnu_internal::xwrite
static streamsize xwrite(int fd, const char* s, streamsize n)
{
    streamsize nleft = n;
    for (;;) {
        const streamsize ret = ::write(fd, s, nleft);
        if (ret == -1L && errno == EINTR)
            continue;
        if (ret == -1L)
            break;

        nleft -= ret;
        if (nleft == 0)
            break;

        s += ret;
    }
    return n - nleft;
}

// 003737f0
__basic_file<char>::__basic_file(__c_lock*) throw() : _M_cfile(0), _M_cfile_created(false) {}

// 003739e8
__basic_file<char>::~__basic_file()
{
    this->close();
}

// 00373800
__basic_file<char>* __basic_file<char>::sys_open(FILE* file, ios_base::openmode) throw()
{
    __basic_file* ret = 0;
    if (!this->is_open() && file) {
        int err;
        errno = 0;
        // _M_cfile is still null here: this flushes every stream
        do
            err = this->sync();
        while (err && errno == EINTR);
        if (!err) {
            _M_cfile = file;
            _M_cfile_created = false;
            ret = this;
        }
    }
    return ret;
}

// 00373868 (unexpected 003738e4)
__basic_file<char>* __basic_file<char>::sys_open(int fd, ios_base::openmode mode) throw()
{
    __basic_file* ret = 0;
    const char* c_mode = fopen_mode(mode);
    if (c_mode && !this->is_open() && (_M_cfile = ::fdopen(fd, c_mode))) {
        char* buf = 0;
        _M_cfile_created = true;
        if (fd == 0)
            ::setvbuf(_M_cfile, buf, _IONBF, 0);
        ret = this;
    }
    return ret;
}

// 003738f4
__basic_file<char>* __basic_file<char>::open(const char* name, ios_base::openmode mode, int)
{
    __basic_file* ret = 0;
    const char* c_mode = fopen_mode(mode);
    if (c_mode && !this->is_open()) {
        if ((_M_cfile = ::fopen(name, c_mode))) {
            _M_cfile_created = true;
            ret = this;
        }
    }
    return ret;
}

// 0037394c
bool __basic_file<char>::is_open() const throw()
{
    return _M_cfile != 0;
}

// 0037395c (bionic reads the short _file field of the FILE)
int __basic_file<char>::fd() throw()
{
    return ::fileno(_M_cfile);
}

// 00373968
FILE* __basic_file<char>::file() throw()
{
    return _M_cfile;
}

// 00373970
__basic_file<char>* __basic_file<char>::close()
{
    __basic_file* ret = 0;
    if (this->is_open()) {
        int err = 0;
        if (_M_cfile_created) {
            errno = 0;
            do
                err = ::fclose(_M_cfile);
            while (err && errno == EINTR);
        }
        _M_cfile = 0;
        if (!err)
            ret = this;
    }
    return ret;
}

// 003739fc
streamsize __basic_file<char>::xsgetn(char* s, streamsize n)
{
    streamsize ret;
    do
        ret = ::read(this->fd(), s, n);
    while (ret == -1L && errno == EINTR);
    return ret;
}

// 00373a4c
streamsize __basic_file<char>::xsputn(const char* s, streamsize n)
{
    return xwrite(this->fd(), s, n);
}

// 00373a58 (no writev: two writes)
streamsize __basic_file<char>::xsputn_2(const char* s1, streamsize n1, const char* s2, streamsize n2)
{
    streamsize ret = 0;
    if (n1)
        ret = xwrite(this->fd(), s1, n1);
    if (ret == n1)
        ret += xwrite(this->fd(), s2, n2);
    return ret;
}

// 00373ab0 (unexpected 00373b18); off_t is 32 bits on the device
streamoff __basic_file<char>::seekoff(streamoff off, ios_base::seekdir way) throw()
{
    if (off > INT32_MAX || off < INT32_MIN)
        return -1L;
    return ::lseek(this->fd(), (off_t)off, way);
}

// 00373b28
int __basic_file<char>::sync()
{
    return ::fflush(_M_cfile);
}

// 00373b30
streamsize __basic_file<char>::showmanyc()
{
    int num = 0;
    int r = ::ioctl(this->fd(), FIONREAD, &num);
    if (!r && num >= 0)
        return num;
    return 0;
}

} // namespace zamf_rt
