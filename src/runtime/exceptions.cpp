// libsupc++ eh_exception.cc, new_handler.cc bits, tinfo.cc bad_cast/bad_typeid; gnustl functexcept.cc,
// stdexcept.cc, system_error.cc, functional.cc, regex.cc and the ios_base::failure members of ios.cc.
#include "rt_exception.h"
#include "rt_ios.h"

#include <string.h>

namespace zamf_rt {

// 0036d8e0 (complete), 0036d9c4 (deleting)
exception::~exception() throw()
{
}

// 0036d950
const char* exception::what() const throw()
{
    return "std::exception";
}

// 0036d8f8 (complete), 0036d9a8 (deleting)
bad_exception::~bad_exception() throw()
{
}

// 0036d960
const char* bad_exception::what() const throw()
{
    return "std::bad_exception";
}

// 0036c908 (complete), 0036c930 (deleting)
bad_alloc::~bad_alloc() throw()
{
}

// 0036c8f8
const char* bad_alloc::what() const throw()
{
    return "std::bad_alloc";
}

// 0036c95c (complete), 0036c984 (deleting)
bad_cast::~bad_cast() throw()
{
}

// 0036c94c
const char* bad_cast::what() const throw()
{
    return "std::bad_cast";
}

// 0036c9b0 (complete), 0036c9d8 (deleting)
bad_typeid::~bad_typeid() throw()
{
}

// 0036c9a0
const char* bad_typeid::what() const throw()
{
    return "std::bad_typeid";
}

// stdexcept.cc

// 003332c8
logic_error::logic_error(const string& arg) : exception(), _M_msg(arg)
{
}

// 00333128 (complete), 003332ac (deleting)
logic_error::~logic_error() throw()
{
}

// 00332fbc
const char* logic_error::what() const throw()
{
    return _M_msg.c_str();
}

// 003332fc
domain_error::domain_error(const string& arg) : logic_error(arg)
{
}

// 00333268 (complete), 00333290 (deleting)
domain_error::~domain_error() throw()
{
}

// 00333324
invalid_argument::invalid_argument(const string& arg) : logic_error(arg)
{
}

// 00333224 (complete), 0033324c (deleting)
invalid_argument::~invalid_argument() throw()
{
}

// 0033334c
length_error::length_error(const string& arg) : logic_error(arg)
{
}

// 003331e0 (complete), 00333208 (deleting)
length_error::~length_error() throw()
{
}

// 00333374
out_of_range::out_of_range(const string& arg) : logic_error(arg)
{
}

// 0033319c (complete), 003331c4 (deleting)
out_of_range::~out_of_range() throw()
{
}

// 0033339c
runtime_error::runtime_error(const string& arg) : exception(), _M_msg(arg)
{
}

// 00332fcc (complete), 0033310c (deleting)
runtime_error::~runtime_error() throw()
{
}

// 00332fc4
const char* runtime_error::what() const throw()
{
    return _M_msg.c_str();
}

// 003333d0
range_error::range_error(const string& arg) : runtime_error(arg)
{
}

// 003330c8 (complete), 003330f0 (deleting)
range_error::~range_error() throw()
{
}

// 003333f8
overflow_error::overflow_error(const string& arg) : runtime_error(arg)
{
}

// 00333084 (complete), 003330ac (deleting)
overflow_error::~overflow_error() throw()
{
}

// 00333420
underflow_error::underflow_error(const string& arg) : runtime_error(arg)
{
}

// 00333040 (complete), 00333068 (deleting)
underflow_error::~underflow_error() throw()
{
}

// ios.cc

// 003302bc
ios_base::failure::failure(const string& str) throw() : _M_msg(str)
{
}

// 0033022c (complete), 00330224 (deleting)
ios_base::failure::~failure() throw()
{
}

const char* ios_base::failure::what() const throw()
{
    return _M_msg.c_str();
}

// system_error.cc

error_category::~error_category()
{
}

string error_code::message() const
{
    return category().message(value());
}

namespace {

class generic_error_category : public error_category {
public:
    // 00333468 (complete), 003335a4 (deleting)
    virtual ~generic_error_category() {}

    virtual const char* name() const { return "generic"; }

    // 00333544
    virtual string message(int i) const
    {
        // these are the same for the generic and the system category
        return string(::strerror(i));
    }
};

class system_error_category : public error_category {
public:
    // 00333660 (complete)
    virtual ~system_error_category() {}

    virtual const char* name() const { return "system"; }

    // 00333574
    virtual string message(int i) const { return string(::strerror(i)); }
};

const generic_error_category generic_category_instance{};
const system_error_category system_category_instance{};

} // namespace

const error_category& system_category() throw()
{
    return system_category_instance;
}

// 00333688
const error_category& generic_category() throw()
{
    return generic_category_instance;
}

system_error::system_error(error_code ec) : runtime_error(ec.message()), _M_code(ec)
{
}

// 0033361c (complete), 00333644 (deleting)
system_error::~system_error() throw()
{
}

// future.cc

namespace {

class future_error_category : public error_category {
public:
    virtual const char* name() const { return "future"; }
    virtual string message(int ec) const
    {
        switch (ec) {
        case 1:
            return string("Future already retrieved");
        case 2:
            return string("Promise already satisfied");
        case 3:
            return string("No associated state");
        case 4:
            return string("Broken promise");
        default:
            return string("Unknown error");
        }
    }
};

} // namespace

// 00334060 (guard abort landing pad 003340dc): a guarded function static, destroyed at exit.
const error_category& future_category()
{
    static const future_error_category __fec;
    return __fec;
}

future_error::future_error(error_code ec) : logic_error(string("std::future_error")), _M_code(ec)
{
}

// 00333e74 (complete), 00333e9c (deleting)
future_error::~future_error() throw()
{
}

// 00333f10
const char* future_error::what() const throw()
{
    // faithful: the message string is a temporary
    return _M_code.message().c_str();
}

// functional.cc

// 003301e0 (complete), 00330208 (deleting)
bad_function_call::~bad_function_call() throw()
{
}

// regex.cc

// 00333dc0
regex_error::regex_error(regex_constants::error_type ecode) : runtime_error(string("regex_error")), _M_code(ecode)
{
}

// 00333d7c (complete)
regex_error::~regex_error() throw()
{
}

// functexcept.cc

// 0032fa14
void __throw_bad_exception()
{
    throw bad_exception();
}

// 0032fa60
void __throw_bad_alloc()
{
    throw bad_alloc();
}

// 0032faac
void __throw_bad_cast()
{
    throw bad_cast();
}

// 0032faf8
void __throw_bad_typeid()
{
    throw bad_typeid();
}

// 0032fb44 (landing pad 0032fb9c)
void __throw_logic_error(const char* s)
{
    throw logic_error(string(s));
}

// 0032fbbc (landing pad 0032fc14)
void __throw_domain_error(const char* s)
{
    throw domain_error(string(s));
}

// 0032fc34 (landing pad 0032fc8c)
void __throw_invalid_argument(const char* s)
{
    throw invalid_argument(string(s));
}

// 0032fcac (landing pad 0032fd04)
void __throw_length_error(const char* s)
{
    throw length_error(string(s));
}

// 0032fd24 (landing pad 0032fd7c)
void __throw_out_of_range(const char* s)
{
    throw out_of_range(string(s));
}

// 0032fd9c (landing pad 0032fdf4)
void __throw_runtime_error(const char* s)
{
    throw runtime_error(string(s));
}

// 0032fe14 (landing pad 0032fe6c)
void __throw_range_error(const char* s)
{
    throw range_error(string(s));
}

// 0032fe8c (landing pad 0032fee4)
void __throw_overflow_error(const char* s)
{
    throw overflow_error(string(s));
}

// 0032ff04 (landing pad 0032ff5c)
void __throw_underflow_error(const char* s)
{
    throw underflow_error(string(s));
}

// 0032ff7c (landing pad 0032ffd4)
void __throw_ios_failure(const char* s)
{
    throw ios_base::failure(string(s));
}

// 0032ffe8 (landing pad 00330074)
void __throw_system_error(int i)
{
    throw system_error(error_code(i, generic_category()));
}

// 00330098 (landing pad 00330120)
void __throw_future_error(int i)
{
    throw future_error(error_code(i, future_category()));
}

// 00330148
void __throw_bad_function_call()
{
    throw bad_function_call();
}

// 00330194 (landing pad 003301cc)
void __throw_regex_error(regex_constants::error_type ecode)
{
    throw regex_error(ecode);
}

} // namespace zamf_rt
