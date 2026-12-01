// libstdc++ vterminate.cc: the terminate handler that prints the uncaught exception's type and what().
#include "rt_eh.h"
#include "rt_exception.h"

#include <stdio.h>
#include <stdlib.h>

namespace zamf_rt {

namespace __cxxabiv1 {
char* __cxa_demangle(const char* mangled_name, char* output_buffer, size_t* length, int* status);
}

namespace __gnu_cxx {

using namespace __cxxabiv1;

// 00373c84
void __verbose_terminate_handler()
{
    static bool terminating; // 0045984c
    if (terminating) {
        fputs("terminate called recursively\n", stderr);
        abort();
    }
    terminating = true;

    // terminate also comes from a rethrow with no exception.
    type_info* t = __cxa_current_exception_type();
    if (t) {
        // the mangled name
        const char* name = t->name();
        {
            int status = -1;
            char* dem = nullptr;

            dem = __cxa_demangle(name, nullptr, nullptr, &status);

            fputs("terminate called after throwing an instance of '", stderr);
            if (status == 0)
                fputs(dem, stderr);
            else
                fputs(name, stderr);
            fputs("'\n", stderr);

            if (status == 0)
                free(dem);
        }

        // an exception derived from std::exception says more.
        try {
            throw;
        } catch (const exception& exc) {
            const char* w = exc.what();
            fputs("  what():  ", stderr);
            fputs(w, stderr);
            fputs("\n", stderr);
        } catch (...) {
        }
    } else {
        fputs("terminate called without an active exception\n", stderr);
    }
    abort();
}

} // namespace __gnu_cxx

} // namespace zamf_rt
