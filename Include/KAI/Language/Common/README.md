# Common

All this functionality is common to all languages used.

## Errors

`LexerCommon::CreateErrorMessage` formats lexer and parser errors for every
language built on this framework:

```
1:15: Unterminated string literal

print("foo" + "bar')
              ^
```

- The position is `line:column`, both 1-based, as Sigma reports its own
  errors.
- The message is followed by up to two lines of context either side, with a
  caret under the column.
- Lexers report through `LexError` (at the current character) or
  `LexErrorAt` (at a given line and column). An unterminated string points at
  its opening quote.
- Parsers report through `CreateErrorMessage(Current(), ...)`, at the token
  they could not use.
- The first error is kept. While `failed` is set, `Fail` does not replace
  `error`, because a later failure is usually a caller giving up because of
  the first one (a missing `)` after an argument that already failed). Code
  that backtracks clears `failed` before trying again.

## Source positions for runtime errors

`TranslatorCommon` records where each element of a code array came from, so
the Executor can report a runtime error at its line and column.

- `BeginSource(text)` at the start of a translation, `PublishSourceMaps()`
  when it succeeds. `TranslatorBase::Translate` and `RhoTranslator::Translate`
  do both.
- Each `TranslateNode` opens `const auto at = At(node->GetToken());`. Code
  appended while it is alive (`Append`, `AppendOp`, `AppendDirectOperation`)
  is recorded at that token, and the enclosing position comes back when it
  ends. So in `a + b` the `+` is recorded at the operator, after `a` and `b`
  at their own tokens. A token the parser made itself (no lexer) keeps the
  enclosing position.
- Constant folding replaces the last elements of a code array, and their
  entries with them. Code written to an array some other way has no
  position unless it calls `RecordLast`.
- `SetPositionMap` rewrites every position before it is published. Sigma uses
  it so its errors point at the Sigma source, not the Rho it generates.

`FormatAtSource` (in `KAI/Core/SourceMap.h`) prints a message at a position
in the same form as `CreateErrorMessage`.

Integer constant folding does not fold `x / 0`, so the division runs and
reports `Division by zero` at the operator.
