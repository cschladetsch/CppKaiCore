#pragma once

#include <KAI/Executor/Continuation.h>
#include <KAI/Executor/Operation.h>
#include <KAI/Language/Common/ProcessCommon.h>
#include <KAI/Language/Common/Structure.h>
#include <KAI/Core/SourceMap.h>

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

KAI_BEGIN

/// Common to all systems that translate from a text stream to a Continuation
struct TranslatorCommon : ProcessCommon {
   public:
    TranslatorCommon(Registry &r);

    virtual Pointer<Continuation> Translate(
        const char *text, Structure = Structure::Statement) = 0;

    std::string ToString() const;

    void PushNew();
    Pointer<Continuation>
    Pop();  // fault in system: only continuations can be pushed/popped
    Pointer<Continuation> Top();
    Pointer<const Continuation> Top() const;
    virtual Pointer<Continuation> Result() { return Top(); }

    void Append(Object const &ob);

    template <class T>
    void AppendNew(T val) {
        Append(reg_->New<T>(val));
    }

    // Append an operation to the current continuation
    void AppendOp(Operation::Type op);

    // Add operations directly to the continuation without wrapping in another
    // continuation Used by Rho language to avoid unnecessary nesting and allow
    // proper evaluation
    void AppendDirectOperation(Operation::Type op);

    // Mark the current continuation as a Rho expression
    // This helps the executor identify and properly evaluate Rho expressions
    void MarkAsRhoExpression();

    // Add literal values directly to the code array
    // This helps avoid unnecessary wrapping in Rho expressions
    template <typename T>
    void AppendLiteral(const T &value) {
        // Use explicit type parameter for New to ensure proper type
        // identification
        Object obj = reg_->New<T>(value);

        // Add debug logging to track type information
        KAI_TRACE() << "AppendLiteral: Created value of type: "
                    << obj.GetClass()->GetName().ToString()
                    << ", value: " << obj.ToString();

        Append(obj);
    }

    struct Exception {};
    struct Unsupported : Exception {};

    // Source positions, so a runtime error can name its line and column.
    // Code appended while a PositionScope is alive is recorded at its
    // position, one entry per code-array element, and the tables are handed
    // to the Registry once a translation succeeds.

    /// Starts recording for a new input; call at the start of Translate.
    void BeginSource(const char *text);
    /// Gives the Registry the positions recorded since BeginSource.
    void PublishSourceMaps();

    /// Rewrites every recorded position before it is published, and names
    /// the text the rewritten positions refer to. Sigma uses this to point at
    /// its own source instead of the Rho it generates. An empty map clears it.
    using PositionMap = std::function<SourceLocation(SourceLocation)>;
    void SetPositionMap(PositionMap map, std::shared_ptr<const std::string> source);

    /// Sets the position that appended code is recorded at, and restores the
    /// previous one when it goes out of scope.
    class PositionScope {
       public:
        PositionScope(TranslatorCommon &t, SourceLocation where) : t_(t), saved_(t.position_) {
            t.position_ = where;
        }
        ~PositionScope() { t_.position_ = saved_; }
        PositionScope(const PositionScope &) = delete;
        PositionScope &operator=(const PositionScope &) = delete;

       private:
        TranslatorCommon &t_;
        SourceLocation saved_;
    };

    /// A PositionScope at a token from a lexer; a token made by the parser
    /// (no lexer) keeps the enclosing position.
    template <class Token>
    [[nodiscard]] PositionScope At(const Token &tok) {
        if (tok.lexer != nullptr) return PositionScope(*this, SourceLocation{tok.lineNumber, tok.slice.Start});
        return PositionScope(*this, position_);
    }

    /// Records the last element of `code` at the current position.
    void RecordLast(Pointer<Array> code) { RecordLast(code, position_); }
    void RecordLast(Pointer<Array> code, SourceLocation where);
    /// The recorded position of `code[index]`, if any.
    [[nodiscard]] SourceLocation PositionOf(Pointer<Array> code, int index) const;

   protected:
       std::vector<Pointer<Continuation>> stack_;
       using ProcessCommon::reg_;

       SourceLocation position_;
       std::shared_ptr<const std::string> sourceText_;
       std::unordered_map<Handle, std::shared_ptr<SourceMap>, HashHandle> maps_;
       PositionMap positionMap_;
       std::shared_ptr<const std::string> mappedSource_;
};

KAI_END
