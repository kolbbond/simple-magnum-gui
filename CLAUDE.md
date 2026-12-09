# CLAUDE.md

Project instructions for Claude Code.

<!-- pan-init:start:cxx (managed by /pan-init — do not edit between markers) -->

## C++ style

All C++ must conform to the project's `.clang-format` and `.clang-tidy` in the
repo root. These configs are the source of truth — when a diagnostic suggests a
formatting fix, run the tool rather than hand-editing.

### clang-format
- Run `clang-format -i <file>` on every modified C++ file before committing.
- House settings (informational — the repo's `.clang-format` wins): LLVM base,
  4-space indent, 140-column limit, no tabs, compact namespaces, short
  blocks/functions/ifs allowed on one line, pointer left-aligned (`int* p`),
  includes not sorted.

### clang-tidy
- Run `clang-tidy <file>` on modified files.
- Enabled groups: `clang-analyzer-*`, `bugprone-*`, `performance-*`,
  `modernize-*`, `readability-*`, `portability-*`.
- Prefer `modernize-use-override`; avoid trailing return types.
- **Do NOT use `auto`** for definitions. Always use explicit types. The only
  exception is iterators (and genuinely unspellable STL types).
- **Avoid `using`** — no `using namespace` directives (never in headers) and no
  `using`-declarations that pull names into scope. Spell out qualified names
  (`std::vector`, `std::string`) so every identifier's origin is explicit.
- Cognitive-complexity threshold: 100.

### Building
- **Cap parallel builds.** `make -j`, `ninja`, `cmake --build -j` are
  resource-hungry; use a fixed cap (e.g. `-j 5` on estate's 8 threads), leaving
  at least 3 threads free so the machine stays usable. Never bare `-j`; go
  higher only with explicit human approval. Don't run heavy builds
  concurrently from parallel agents/worktrees.

### Comments
- **Laconic.** Comment the *why*, not the *what* — the code already says what it
  does. A short clause beats a sentence; a sentence beats a paragraph.
- No comments that restate the next line, no banner blocks, no commented-out
  code. Match the comment density of the surrounding file.

<!-- pan-init:end:cxx -->
