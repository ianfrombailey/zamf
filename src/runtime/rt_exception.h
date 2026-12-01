// gnustl/libsupc++ exception classes: <exception>, <new>, <typeinfo>, <stdexcept>, <system_error> and friends.
#pragma once

#include "rt_string.h"

namespace zamf_rt {

class exception {
public:
    exception() throw() {}
    virtual ~exception() throw();
    virtual const char* what() const throw();
};

class bad_exception : public exception {
public:
    bad_exception() throw() {}
    virtual ~bad_exception() throw();
    virtual const char* what() const throw();
};

class bad_alloc : public exception {
public:
    bad_alloc() throw() {}
    virtual ~bad_alloc() throw();
    virtual const char* what() const throw();
};

class bad_cast : public exception {
public:
    bad_cast() throw() {}
    virtual ~bad_cast() throw();
    virtual const char* what() const throw();
};

class bad_typeid : public exception {
public:
    bad_typeid() throw() {}
    virtual ~bad_typeid() throw();
    virtual const char* what() const throw();
};

class logic_error : public exception {
    string _M_msg; // 0x04
public:
    explicit logic_error(const string& arg);
    virtual ~logic_error() throw();
    virtual const char* what() const throw();
};

class domain_error : public logic_error {
public:
    explicit domain_error(const string& arg);
    virtual ~domain_error() throw();
};

class invalid_argument : public logic_error {
public:
    explicit invalid_argument(const string& arg);
    virtual ~invalid_argument() throw();
};

class length_error : public logic_error {
public:
    explicit length_error(const string& arg);
    virtual ~length_error() throw();
};

class out_of_range : public logic_error {
public:
    explicit out_of_range(const string& arg);
    virtual ~out_of_range() throw();
};

class runtime_error : public exception {
    string _M_msg; // 0x04
public:
    explicit runtime_error(const string& arg);
    virtual ~runtime_error() throw();
    virtual const char* what() const throw();
};

class range_error : public runtime_error {
public:
    explicit range_error(const string& arg);
    virtual ~range_error() throw();
};

class overflow_error : public runtime_error {
public:
    explicit overflow_error(const string& arg);
    virtual ~overflow_error() throw();
};

class underflow_error : public runtime_error {
public:
    explicit underflow_error(const string& arg);
    virtual ~underflow_error() throw();
};

class error_category;

class error_code {
public:
    error_code(int v, const error_category& cat) : _M_value(v), _M_cat(&cat) {}
    int value() const { return _M_value; }
    const error_category& category() const { return *_M_cat; }
    string message() const;

private:
    int _M_value;                 // 0x00
    const error_category* _M_cat; // 0x04
};

class error_category {
public:
    error_category() {}
    virtual ~error_category();
    virtual const char* name() const = 0;
    virtual string message(int) const = 0;
};

const error_category& generic_category() throw();
const error_category& system_category() throw();

class system_error : public runtime_error {
    error_code _M_code; // 0x08
public:
    system_error(error_code ec = error_code(0, generic_category()));
    virtual ~system_error() throw();
};

const error_category& future_category();

class future_error : public logic_error {
    error_code _M_code; // 0x08
public:
    explicit future_error(error_code ec);
    virtual ~future_error() throw();
    virtual const char* what() const throw();
};

class bad_function_call : public exception {
public:
    virtual ~bad_function_call() throw();
};

namespace regex_constants {
typedef unsigned error_type;
}

class regex_error : public runtime_error {
    regex_constants::error_type _M_code; // 0x08
public:
    explicit regex_error(regex_constants::error_type ecode);
    virtual ~regex_error() throw();
    regex_constants::error_type code() const { return _M_code; }
};

void __throw_bad_exception();
void __throw_bad_alloc();
void __throw_bad_cast();
void __throw_bad_typeid();
void __throw_domain_error(const char* s);
void __throw_invalid_argument(const char* s);
void __throw_runtime_error(const char* s);
void __throw_range_error(const char* s);
void __throw_overflow_error(const char* s);
void __throw_underflow_error(const char* s);
void __throw_ios_failure(const char* s);
void __throw_system_error(int i);
void __throw_future_error(int i);
void __throw_bad_function_call();
void __throw_regex_error(regex_constants::error_type ecode);

} // namespace zamf_rt
