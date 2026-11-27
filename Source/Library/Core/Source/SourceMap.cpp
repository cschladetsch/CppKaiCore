#include <KAI/Core/SourceMap.h>

#include <sstream>

KAI_BEGIN

namespace {

// Line `n` (0-based) of `source`, without its line ending; empty past the end.
std::string LineOf(const std::string &source, int n) {
    std::size_t start = 0;
    for (int line = 0; line < n; ++line) {
        start = source.find('\n', start);
        if (start == std::string::npos) return {};
        ++start;
    }
    std::size_t end = source.find('\n', start);
    std::string text = source.substr(start, end == std::string::npos ? std::string::npos : end - start);
    if (!text.empty() && text.back() == '\r') text.pop_back();
    return text;
}

}  // namespace

std::string FormatAtSource(const std::string &source, SourceLocation where, const std::string &message) {
    if (!where.Known()) return message;

    std::ostringstream out;
    out << where.line + 1 << ':' << where.column + 1 << ": " << message;

    const std::string line = LineOf(source, where.line);
    if (line.empty()) return out.str();

    // The source line, then a caret under the column. Tabs are kept in the
    // padding so the caret lines up however the terminal draws them.
    out << "\n\n" << line << '\n';
    for (int n = 0; n < where.column && n < static_cast<int>(line.size()); ++n)
        out << (line[n] == '\t' ? '\t' : ' ');
    out << '^';
    return out.str();
}

KAI_END
