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
