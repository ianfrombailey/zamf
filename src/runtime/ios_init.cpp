// gnustl ios_init.cc and globals_io.cc: the standard stream objects and ios_base::Init.
#include "rt_filebuf.h"
#include "rt_stdio_sync_filebuf.h"
#include "rt_streams.h"

#include <new>

namespace zamf_rt {

using __gnu_cxx::stdio_filebuf;

// globals_io.cc: raw storage, constructed by ios_base::Init and never destroyed
#define RT_FAKE(T, name) alignas(T) static char s_##name[sizeof(T)]
RT_FAKE(ostream, cout);
RT_FAKE(istream, cin);
RT_FAKE(ostream, cerr);
RT_FAKE(ostream, clog);
RT_FAKE(wostream, wcout);
RT_FAKE(wistream, wcin);
RT_FAKE(wostream, wcerr);
RT_FAKE(wostream, wclog);
RT_FAKE(stdio_sync_filebuf<char>, buf_cout_sync);
RT_FAKE(stdio_sync_filebuf<char>, buf_cin_sync);
RT_FAKE(stdio_sync_filebuf<char>, buf_cerr_sync);
RT_FAKE(stdio_sync_filebuf<wchar_t>, buf_wcout_sync);
RT_FAKE(stdio_sync_filebuf<wchar_t>, buf_wcin_sync);
RT_FAKE(stdio_sync_filebuf<wchar_t>, buf_wcerr_sync);
RT_FAKE(stdio_filebuf<char>, buf_cout);
RT_FAKE(stdio_filebuf<char>, buf_cin);
RT_FAKE(stdio_filebuf<char>, buf_cerr);
RT_FAKE(stdio_filebuf<wchar_t>, buf_wcout);
RT_FAKE(stdio_filebuf<wchar_t>, buf_wcin);
RT_FAKE(stdio_filebuf<wchar_t>, buf_wcerr);
#undef RT_FAKE

ostream& cout = reinterpret_cast<ostream&>(s_cout);
istream& cin = reinterpret_cast<istream&>(s_cin);
ostream& cerr = reinterpret_cast<ostream&>(s_cerr);
ostream& clog = reinterpret_cast<ostream&>(s_clog);
wostream& wcout = reinterpret_cast<wostream&>(s_wcout);
wistream& wcin = reinterpret_cast<wistream&>(s_wcin);
wostream& wcerr = reinterpret_cast<wostream&>(s_wcerr);
wostream& wclog = reinterpret_cast<wostream&>(s_wclog);

_Atomic_word ios_base::Init::_S_refcount;
bool ios_base::Init::_S_synced_with_stdio = true;

// 00330308 (+ landing pad 003307d8)
ios_base::Init::Init()
{
    if (__sync_fetch_and_add_4(&_S_refcount, 1) == 0) {
        // standard streams default to synced with "C" operations
        _S_synced_with_stdio = true;

        stdio_sync_filebuf<char>* buf_cout = new (s_buf_cout_sync) stdio_sync_filebuf<char>(stdout);
        stdio_sync_filebuf<char>* buf_cin = new (s_buf_cin_sync) stdio_sync_filebuf<char>(stdin);
        stdio_sync_filebuf<char>* buf_cerr = new (s_buf_cerr_sync) stdio_sync_filebuf<char>(stderr);

        new (&cout) ostream(buf_cout);
        new (&cin) istream(buf_cin);
        new (&cerr) ostream(buf_cerr);
        new (&clog) ostream(buf_cerr);
        cin.tie(&cout);
        cerr.setf(ios_base::unitbuf);
        // lwg 455
        cerr.tie(&cout);

        stdio_sync_filebuf<wchar_t>* buf_wcout = new (s_buf_wcout_sync) stdio_sync_filebuf<wchar_t>(stdout);
        stdio_sync_filebuf<wchar_t>* buf_wcin = new (s_buf_wcin_sync) stdio_sync_filebuf<wchar_t>(stdin);
        stdio_sync_filebuf<wchar_t>* buf_wcerr = new (s_buf_wcerr_sync) stdio_sync_filebuf<wchar_t>(stderr);

        new (&wcout) wostream(buf_wcout);
        new (&wcin) wistream(buf_wcin);
        new (&wcerr) wostream(buf_wcerr);
        new (&wclog) wostream(buf_wcerr);
        wcin.tie(&wcout);
        wcerr.setf(ios_base::unitbuf);
        wcerr.tie(&wcout);

        // refcount above one so other Init objects never re-initialize the streams
        __sync_fetch_and_add_4(&_S_refcount, 1);
    }
}

// 003308a0 (+ landing pad 00330924)
ios_base::Init::~Init()
{
    if (__sync_fetch_and_add_4(&_S_refcount, -1) == 2) {
        try {
            // flush the standard output streams (27.4.2.1.6)
            cout.flush();
            cerr.flush();
            clog.flush();
            wcout.flush();
            wcerr.flush();
            wclog.flush();
        } catch (...) {
        }
    }
}

// 00330950 (+ landing pad 00330b68)
bool ios_base::sync_with_stdio(bool sync)
{
    // lwg 49
    bool ret = ios_base::Init::_S_synced_with_stdio;

    // turn off sync with C FILE* for the standard streams iff they are synced now
    if (!sync && ret) {
        // make sure the standard streams are constructed
        ios_base::Init init;

        ios_base::Init::_S_synced_with_stdio = sync;

        reinterpret_cast<stdio_sync_filebuf<char>*>(s_buf_cout_sync)->~stdio_sync_filebuf();
        reinterpret_cast<stdio_sync_filebuf<char>*>(s_buf_cin_sync)->~stdio_sync_filebuf();
        reinterpret_cast<stdio_sync_filebuf<char>*>(s_buf_cerr_sync)->~stdio_sync_filebuf();
        reinterpret_cast<stdio_sync_filebuf<wchar_t>*>(s_buf_wcout_sync)->~stdio_sync_filebuf();
        reinterpret_cast<stdio_sync_filebuf<wchar_t>*>(s_buf_wcin_sync)->~stdio_sync_filebuf();
        reinterpret_cast<stdio_sync_filebuf<wchar_t>*>(s_buf_wcerr_sync)->~stdio_sync_filebuf();

        // new buffers for the standard streams, the streams themselves are kept
        stdio_filebuf<char>* buf_cout = new (s_buf_cout) stdio_filebuf<char>(stdout, ios_base::out);
        stdio_filebuf<char>* buf_cin = new (s_buf_cin) stdio_filebuf<char>(stdin, ios_base::in);
        stdio_filebuf<char>* buf_cerr = new (s_buf_cerr) stdio_filebuf<char>(stderr, ios_base::out);
        cout.rdbuf(buf_cout);
        cin.rdbuf(buf_cin);
        cerr.rdbuf(buf_cerr);
        clog.rdbuf(buf_cerr);

        stdio_filebuf<wchar_t>* buf_wcout = new (s_buf_wcout) stdio_filebuf<wchar_t>(stdout, ios_base::out);
        stdio_filebuf<wchar_t>* buf_wcin = new (s_buf_wcin) stdio_filebuf<wchar_t>(stdin, ios_base::in);
        stdio_filebuf<wchar_t>* buf_wcerr = new (s_buf_wcerr) stdio_filebuf<wchar_t>(stderr, ios_base::out);
        wcout.rdbuf(buf_wcout);
        wcin.rdbuf(buf_wcin);
        wcerr.rdbuf(buf_wcerr);
        wclog.rdbuf(buf_wcerr);
    }
    return ret;
}

} // namespace zamf_rt
