#include "KAI/Language/Common/Process.h"

#include <cstdarg>

using namespace std;

KAI_BEGIN

bool Process::Fail(const string &err) const {
    // The first error is the one to report: later ones are usually callers
    // failing because of it. Clearing `failed` (to try something else)
    // lets the next error through.
    if (!failed) error = err;
    failed = true;

    return false;
}

bool Process::Fail(const char *fmt, ...) const {
    va_list ap;
    va_start(ap, fmt);
    char buffer[BUFSIZ];
#ifdef WIN32
    vsprintf_s(buffer, fmt, ap);
#else
    vsprintf(buffer, fmt, ap);
#endif

    return Fail(string(buffer));
}

KAI_END
