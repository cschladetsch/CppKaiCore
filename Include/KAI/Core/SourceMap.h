#pragma once

#include <KAI/Core/Config/Base.h>

#include <memory>
#include <string>
#include <vector>

KAI_BEGIN

/// A place in source text: 0-based line and column. Unknown when line < 0.
struct SourceLocation {
    int line = -1;
    int column = -1;

    [[nodiscard]] bool Known() const { return line >= 0; }
};

/// Where each entry of one code array came from, so a runtime error can name
/// the line and column of the instruction that failed. Translators build one
/// per continuation they create; the Registry keeps it by the code array's
/// handle (see Registry::SetSourceMap).
struct SourceMap {
    /// The text the positions refer to.
    std::shared_ptr<const std::string> source;
    /// One location per code-array entry; shorter when the tail is unknown.
    std::vector<SourceLocation> at;

    [[nodiscard]] SourceLocation At(int index) const {
        return index >= 0 && index < static_cast<int>(at.size()) ? at[index] : SourceLocation{};
    }

    /// Records the location of entry `index`, growing the table as needed.
    void Set(int index, SourceLocation where) {
        if (index < 0) return;
        if (index >= static_cast<int>(at.size())) at.resize(index + 1);
        at[index] = where;
    }

    /// Drops entries from `index` on, as when code is removed from the end.
    void Truncate(int index) {
        if (index >= 0 && index < static_cast<int>(at.size())) at.resize(index);
    }
};

/// Formats `message` at `where` as `line:column: message`, both 1-based,
/// followed by the source line and a caret under the column, the way lexer
/// and parser errors are printed. Without a known location it returns
/// `message` unchanged.
std::string FormatAtSource(const std::string &source, SourceLocation where, const std::string &message);

KAI_END
