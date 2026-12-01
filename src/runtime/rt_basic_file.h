// gnustl <bits/basic_file.h> (basic_file_stdio.h): __basic_file<char>, the FILE wrapper under basic_filebuf.
#pragma once

#include "rt_ios.h"

#include <stdio.h>

namespace zamf_rt {

typedef int __c_lock;

template <class C> class __basic_file;

template <> class __basic_file<char> {
public:
    FILE* _M_cfile;          // +0x00
    bool _M_cfile_created;   // +0x04

    __basic_file(__c_lock* lock = 0) throw();
    ~__basic_file();

    __basic_file* open(const char* name, ios_base::openmode mode, int prot = 0664);
    __basic_file* sys_open(FILE* file, ios_base::openmode) throw();
    __basic_file* sys_open(int fd, ios_base::openmode mode) throw();
    __basic_file* close();
    bool is_open() const throw();
    int fd() throw();
    FILE* file() throw();
    streamsize xsputn(const char* s, streamsize n);
    streamsize xsputn_2(const char* s1, streamsize n1, const char* s2, streamsize n2);
    streamsize xsgetn(char* s, streamsize n);
    streamoff seekoff(streamoff off, ios_base::seekdir way) throw();
    int sync();
    streamsize showmanyc();
};

} // namespace zamf_rt
