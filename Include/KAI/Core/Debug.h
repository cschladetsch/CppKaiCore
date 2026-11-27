#pragma once

#include <utility>

#include "KAI/Core/Argument.h"
#include "KAI/Core/Base.h"
#include "KAI/Core/Exception/ExceptionBase.h"
#include "KAI/Core/Exception/FileLocation.h"
#include "KAI/Core/StringStream.h"
#include "KAI/Language/Common/Structure.h"

KAI_BEGIN

StringStream& operator<<(StringStream& s, const Structure& t);
StringStream& operator>>(StringStream& s, Structure& t);

namespace debug {
struct Trace : StringStream {
    enum Type {
        Information,
        Warn,
        Error,
        Fatal,
        Verbose,
    };

    // show the location of the trace, including line number
    static bool traceFileLocation;

    // only show basename of location of trace
    static bool stripPath;

    // trace the function name_ as well
    static bool traceFunction;

    // directory where log files will be stored
    static std::string logDirectory;

    Type type;
    FileLocation fileLocation;
    Trace(FileLocation f, Type t = Information) : type(t), fileLocation(std::move(f)) {}
    ~Trace();

    template <class T> StringStream& operator<<(const T& x)
    {
        static_cast<StringStream&>(*this) << x;
        return *this;
    }

    StringStream& operator<<(const Object& x);

    template <class T> Trace& Write(const char* p, T const& x)
    {
        // TODO: *this << rang::fg::green << P << "='" << rang::fg::yellow << X
        // << rang::fg::gray << "' " << rang::style::reset;
        *this << p << "='" << x << "' ";
        return *this;
    }
};

void MaxTrace();
void MinTrace();

struct EmptySink {
    EmptySink() = default;

    template <class T> EmptySink& operator<<(const T& /*unused*/)
    {
        return *this;
    }
};
}  // namespace debug

// A live trace on channel T. Defined unconditionally so each channel
// (TRACE, VERBOSE) is switched by its own flag, not by KAI_DEBUG_TRACE.
#define KAI_TRACER(F, L, N, T)  \
    KAI_NAMESPACE(debug::Trace) \
    (KAI_NAMESPACE(FileLocation)(F, L, N), KAI_NAMESPACE(debug::Trace::T))

// A disabled channel. The else branch is never taken, so streamed operands
// are never evaluated. Statement-only.
#define KAI_DISABLED_TRACE \
    if (true) {            \
    } else                 \
        KAI_NAMESPACE(debug::EmptySink)()

#ifdef KAI_DEBUG_TRACE
// Base macros with file and line information
#define KAI_TRACE() KAI_TRACER(__FILE__, __LINE__, __FUNCTION__, Information)

// Use our enhanced logger with file and line information for key log macros
#define KAI_LOG_INFO(msg) \
    KAI_NAMESPACE(Logger::InfoWithLocation)(msg, __FILE__, __LINE__)
#define KAI_LOG_WARNING(msg) \
    KAI_NAMESPACE(Logger::WarningWithLocation)(msg, __FILE__, __LINE__)
#define KAI_LOG_ERROR(msg) \
    KAI_NAMESPACE(Logger::ErrorWithLocation)(msg, __FILE__, __LINE__)
#define KAI_LOG_FATAL(msg) \
    KAI_NAMESPACE(Logger::FatalWithLocation)(msg, __FILE__, __LINE__)

// Standard trace macros enhanced with file and line information
#define KAI_TRACE_WARN() KAI_TRACER(__FILE__, __LINE__, __FUNCTION__, Warn)
#define KAI_TRACE_ERROR() KAI_TRACER(__FILE__, __LINE__, __FUNCTION__, Error)
#define KAI_TRACE_FATAL() KAI_TRACER(__FILE__, __LINE__, __FUNCTION__, Fatal)

// Parameterized trace macros that show the file and line
#define KAI_TRACE_0() KAI_TRACE()
#define KAI_TRACE_1(A) KAI_TRACE().Write(#A, A)
#define KAI_TRACE_2(A, B) KAI_TRACE_1(A).Write(#B, B)
#define KAI_TRACE_3(A, B, C) KAI_TRACE_2(A, B).Write(#C, C)
#define KAI_TRACE_4(A, B, C, D) KAI_TRACE_3(A, B, C).Write(#D, D)

// Warning traces with file and line
#define KAI_TRACE_WARN_0() KAI_TRACE_WARN()
#define KAI_TRACE_WARN_1(A) KAI_TRACE_WARN().Write(#A, A)
#define KAI_TRACE_WARN_2(A, B) KAI_TRACE_WARN_1(A).Write(#B, B)
#define KAI_TRACE_WARN_3(A, B, C) KAI_TRACE_WARN_2(A, B).Write(#C, C)
#define KAI_TRACE_WARN_4(A, B, C, D) KAI_TRACE_WARN_3(A, B, C).Write(#D, D)

// Error traces with file and line
#define KAI_TRACE_ERROR_0() KAI_TRACE_ERROR()
#define KAI_TRACE_ERROR_1(A) KAI_TRACE_ERROR().Write(#A, A)
#define KAI_TRACE_ERROR_2(A, B) KAI_TRACE_ERROR_1(A).Write(#B, B)
#define KAI_TRACE_ERROR_3(A, B, C) KAI_TRACE_ERROR_2(A, B).Write(#C, C)
#define KAI_TRACE_ERROR_4(A, B, C, D) KAI_TRACE_ERROR_3(A, B, C).Write(#D, D)

#else
// Empty sink definitions for when tracing is disabled
#define KAI_EMPTY_TRACE_SINK KAI_NAMESPACE(debug::EmptySink)()
#define KAI_EMPTY_TRACE_SINK_1(A) KAI_NAMESPACE(debug::EmptySink)()
#define KAI_EMPTY_TRACE_SINK_2(A, B) KAI_NAMESPACE(debug::EmptySink)()
#define KAI_EMPTY_TRACE_SINK_3(A, B, C) KAI_NAMESPACE(debug::EmptySink)()
#define KAI_EMPTY_TRACE_SINK_4(A, B, C, D) KAI_NAMESPACE(debug::EmptySink)()

// Define empty versions of all macros
#define KAI_TRACE() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_0() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_1(A) KAI_EMPTY_TRACE_SINK_1(A)
#define KAI_TRACE_2(A, B) KAI_EMPTY_TRACE_SINK_2(A, B)
#define KAI_TRACE_3(A, B, C) KAI_EMPTY_TRACE_SINK_3(A, B, C)
#define KAI_TRACE_4(A, B, C, D) KAI_EMPTY_TRACE_SINK_4(A, B, C, D)

#define KAI_TRACE_WARN() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_WARN_0() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_WARN_1(A) KAI_EMPTY_TRACE_SINK_1(A)
#define KAI_TRACE_WARN_2(A, B) KAI_EMPTY_TRACE_SINK_2(A, B)
#define KAI_TRACE_WARN_3(A, B, C) KAI_EMPTY_TRACE_SINK_3(A, B, C)
#define KAI_TRACE_WARN_4(A, B, C, D) KAI_EMPTY_TRACE_SINK_4(A, B, C, D)

#define KAI_TRACE_ERROR() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_ERROR_0() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_ERROR_1(A) KAI_EMPTY_TRACE_SINK_1(A)
#define KAI_TRACE_ERROR_2(A, B) KAI_EMPTY_TRACE_SINK_2(A, B)
#define KAI_TRACE_ERROR_3(A, B, C) KAI_EMPTY_TRACE_SINK_3(A, B, C)
#define KAI_TRACE_ERROR_4(A, B, C, D) KAI_EMPTY_TRACE_SINK_4(A, B, C, D)

#define KAI_TRACE_FATAL() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_FATAL_0() KAI_EMPTY_TRACE_SINK
#define KAI_TRACE_FATAL_1(A) KAI_EMPTY_TRACE_SINK_1(A)
#define KAI_TRACE_FATAL_2(A, B) KAI_EMPTY_TRACE_SINK_2(A, B)
#define KAI_TRACE_FATAL_3(A, B, C) KAI_EMPTY_TRACE_SINK_3(A, B, C)
#define KAI_TRACE_FATAL_4(A, B, C, D) KAI_EMPTY_TRACE_SINK_4(A, B, C, D)

// Also define the empty versions of the new logger macros
#define KAI_LOG_INFO(msg) ((void)0)
#define KAI_LOG_WARNING(msg) ((void)0)
#define KAI_LOG_ERROR(msg) ((void)0)
#define KAI_LOG_FATAL(msg) ((void)0)
#endif

// Verbose channel. Separate from TRACE: either, both or neither may be
// enabled. Enable with KAI_DEBUG_VERBOSE.
#ifdef KAI_DEBUG_VERBOSE
#define KAI_VERBOSE() KAI_TRACER(__FILE__, __LINE__, __FUNCTION__, Verbose)
#define KAI_VERBOSE_0() KAI_VERBOSE()
#define KAI_VERBOSE_1(A) KAI_VERBOSE().Write(#A, A)
#define KAI_VERBOSE_2(A, B) KAI_VERBOSE_1(A).Write(#B, B)
#define KAI_VERBOSE_3(A, B, C) KAI_VERBOSE_2(A, B).Write(#C, C)
#define KAI_VERBOSE_4(A, B, C, D) KAI_VERBOSE_3(A, B, C).Write(#D, D)
#else
#define KAI_VERBOSE() KAI_DISABLED_TRACE
#define KAI_VERBOSE_0() KAI_DISABLED_TRACE
#define KAI_VERBOSE_1(A) KAI_DISABLED_TRACE
#define KAI_VERBOSE_2(A, B) KAI_DISABLED_TRACE
#define KAI_VERBOSE_3(A, B, C) KAI_DISABLED_TRACE
#define KAI_VERBOSE_4(A, B, C, D) KAI_DISABLED_TRACE
#endif

KAI_END
