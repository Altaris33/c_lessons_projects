# Text Concordance and Word-Frequency Analyzer

**Project specification · Version 1.0**  
**Audience:** a beginner-to-intermediate C programmer  
**Implementation language:** ISO C17  
**Learning emphasis:** algorithms, pointers, strings, arrays, structs, functions, and explicit resource ownership

## 1. Purpose and working agreement

Build a command-line program that reads text, identifies distinct words, counts their occurrences, and prints an alphabetically sorted word-frequency index.

An **index** here is a collection of entries associating a word with information about that word. An **in-memory index** exists in the program's memory during execution. It does not imply a database, a hash table, or necessarily fast lookup: the initial version deliberately uses a simple array and linear search.

A full **concordance** also records where words occur. Position tracking is an optional extension; the required first release is a word-frequency analyzer.

You will write the implementation. ChatGPT's role is to clarify requirements, review your design and code, explain defects, and suggest focused exercises. This document supplies contracts and hints, not a complete solution.

In this document:

- **Must** identifies a requirement for the first release.
- **Should** identifies a recommendation that can be changed with an explained tradeoff.
- **Optional** identifies an extension that does not block the first release.

## 2. Scope

### Required first release

The program must:

1. Read standard input or one named file.
2. Process input incrementally, without loading the whole file into memory.
3. Recognize ASCII alphabetic words and normalize them to lowercase.
4. Maintain one entry per distinct word with its occurrence count.
5. Sort entries alphabetically using your own insertion sort.
6. Print deterministic output and a summary.
7. Reject unsupported arguments, capacity violations, counter overflow, and I/O failures clearly.
8. Build with GCC using a Makefile and have repeatable automated tests.

The first release must use fixed-capacity storage. Dynamic allocation is a later milestone, so you can learn bounds, lifetimes, and pointer traversal before adding allocation and resizing.

### Outside the first release

Unicode-aware word segmentation, stemming, stop-word removal, graphical interfaces, concurrency, persistent indexes, recursive directory traversal, and multiple input files are not required. Do not silently implement any of these, since they change observable behavior.

## 3. Exact definition of a word

A word is a **maximal consecutive sequence** of the ASCII letters `A`–`Z` or `a`–`z`.

- Uppercase letters must become their lowercase equivalents.
- Every other byte is a separator, including digits, punctuation, whitespace, NUL bytes, and bytes outside ASCII.
- Consecutive separators do not create empty words.
- A word at end of input must be processed even without a trailing separator.
- Normalization must happen before lookup.

Examples:

| Input | Words |
|---|---|
| `Fox FOX fox` | `fox`, `fox`, `fox` |
| `can't` | `can`, `t` |
| `mother-in-law` | `mother`, `in`, `law` |
| `abc123def` | `abc`, `def` |
| `_hello_` | `hello` |
| `café` encoded as UTF-8 | `caf` |
| `123 !!!` | no words |

This is intentionally a byte-oriented ASCII exercise, not a linguistically complete definition. Locale settings must not change the results. Explicit ASCII classification is appropriate. If you experiment with `<ctype.h>`, remember that functions such as `isalpha` accept only `EOF` or values representable as `unsigned char`, and locale-sensitive classification does not automatically meet this specification.

## 4. Command-line and I/O contract

Executable name: `wordfreq`.

```text
wordfreq             Read standard input.
wordfreq -           Read standard input explicitly.
wordfreq FILE        Read one file.
wordfreq --help      Print usage information and exit successfully.
wordfreq -- FILE     Read one file, including a name beginning with '-'.
```

After `--`, interpret the single operand literally: `wordfreq -- -` opens a file named `-`. A file named `--help` can likewise be opened with `wordfreq -- --help` or `wordfreq ./--help`.

Unknown options, missing operands after `--`, or multiple operands are usage errors. Do not prompt interactively; the program must work in pipelines and redirected tests.

Examples:

```sh
./wordfreq sample.txt
./wordfreq < sample.txt
printf 'The cat and the cat.\n' | ./wordfreq
```

For named input files, prefer binary mode (`"rb"`) to preserve the specified byte interpretation. Do not use string length to determine how much input was read: an embedded NUL is a separator, not end of input.

### Successful output

Write the following to standard output:

1. A header: `word`, one tab, `count`.
2. One line per distinct word, sorted ascending by normalized ASCII spelling. Each line contains the word, one tab, and its decimal count.
3. One blank line.
4. `total_words`, one tab, and the total number of recognized word occurrences.
5. `unique_words`, one tab, and the number of entries.

Every line, including the final line, ends with a newline. Do not include trailing spaces, terminal colors, progress messages, or alignment padding.

For input `The cat and the cat.`, the output is:

```text
word	count
and	1
cat	2
the	2

total_words	5
unique_words	3
```

The separators shown between fields are literal tabs. For empty or separator-only input, print the header, a blank line, and both summary values as zero.

`--help` prints a short usage description to standard output without analyzing input.

### Diagnostics and exit status

Diagnostics go to standard error and should begin with `wordfreq:`. Explain the category and relevant context, such as the input path or configured limit. Exact diagnostic wording is not part of the output contract.

| Status | Meaning |
|---|---|
| `0` | Successful analysis or help |
| `1` | Input/output error, word/index limit exceeded, or counter overflow |
| `2` | Invalid command-line usage |

Complete reading, validation, and sorting before printing the report. An input error or capacity error must produce no report on standard output. If output itself fails, some bytes may already have been written; report the failure when possible and return status `1`. Do not promise to retract partial output.

## 5. Storage model and invariants

Use named constants with these initial defaults:

- `MAX_WORD_LENGTH`: **31 letters**, excluding the terminating NUL.
- `MAX_UNIQUE_WORDS`: **500 distinct words**.

Keep the constants in one authoritative place. Limits are educational constraints, not reasons to accept truncated data.

Suggested types, offered as a design sketch rather than an implementation:

```c
struct Word {
    char text[MAX_WORD_LENGTH + 1];
    size_t count;
};

struct WordIndex {
    struct Word entries[MAX_UNIQUE_WORDS];
    size_t used;
    size_t total_words;
};
```

Use `<stddef.h>` for `size_t`; print it with `%zu`. Choose a deliberate location for the fixed index object rather than copying it between functions or putting large objects on a small stack without thought.

Required invariants:

- `used <= MAX_UNIQUE_WORDS`.
- Only entries in `[entries, entries + used)` are initialized index records.
- Every stored word is nonempty, lowercase ASCII, and NUL-terminated within its array.
- Each normalized spelling occurs in exactly one entry.
- Every stored count is positive.
- The sum of all entry counts equals `total_words`.
- After sorting, spellings are strictly increasing.
- On a failed insertion or increment, index counters and entries remain unchanged.

The index owns the word bytes it stores. Do not store pointers into the tokenizer's temporary buffer: that buffer is reused for the next word.

### Boundary behavior

- A 31-letter word must succeed.
- On encountering the 32nd consecutive letter of a word, abort with a clear error. Do not truncate, split, skip, or count a prefix.
- A full index may still accept repeats of existing words.
- A new distinct word when all 500 entries are used must fail.
- Before incrementing any `size_t` counter, check that the operation is representable, using `SIZE_MAX` from `<stdint.h>` where appropriate.

Search for an existing entry before deciding that a full index cannot accept a word. Validate all affected counters before committing a successful update.

## 6. Functional requirements

### FR-1 — Read bytes correctly

Read incrementally with `fgetc` or a buffered `fread` approach. A character-at-a-time reader is recommended initially. Store the return value of `fgetc` in an `int`, because it must represent every unsigned-byte value and the distinct `EOF` sentinel.

Distinguish end of input from a read error with the stream error indicator. If input fails midway through a word, do not treat that event as a successful end of input.

### FR-2 — Tokenize with bounded storage

Maintain a current-word buffer and an explicit scanning state. Append only if capacity permits. Terminate a completed token with NUL before passing it to string operations. Flush the pending token on normal EOF.

For buffered reading, a word spanning two chunks must remain one word. Chunk boundaries have no linguistic meaning.

### FR-3 — Normalize and update the index

Normalize letters consistently, search the active range, increment an existing entry, or append a copied new entry. Update `total_words` exactly once for each successfully accepted occurrence.

### FR-4 — Sort

Implement insertion sort over the active entries. Compare entire strings lexicographically: for equal prefixes, the shorter word comes first. For example, `a < an < ant < b`.

Move complete records so each count stays attached to its word. Sort once after input is complete; maintaining sorted order during insertion is an optional alternative to investigate later.

### FR-5 — Report and release resources

Print the required format, check output failures, and flush output so buffered write errors can affect the exit status. Close input streams opened by your program, including on error paths. Check relevant close failures before publishing a successful report. Helpers borrowing a stream must not close it.

## 7. Suggested architecture and contracts

A possible layout is:

```text
wordfreq/
    Makefile
    README.md
    include/
        tokenizer.h
        word_index.h
        text_utils.h
        report.h
    src/
        main.c
        tokenizer.c
        word_index.c
        text_utils.c
        report.c
    tests/
        fixtures/
        expected/
        test_text_utils.c
        test_word_index.c
        run_tests.sh
```

Start with fewer files if that helps. Split modules when their responsibilities become clear, rather than building an abstraction framework first.

| Module | Responsibility |
|---|---|
| `main` | Arguments, stream ownership, orchestration, diagnostics, exit status |
| `tokenizer` | Byte scanning, normalization, token boundaries, word-length enforcement |
| `word_index` | Lookup, insertion, count invariants, capacity checks, sorting |
| `text_utils` | Your bounded copy, comparison, and ASCII lowercase operations |
| `report` | Deterministic formatting and output-error propagation |

Illustrative interfaces to consider:

```c
int string_compare(const char *a, const char *b);
bool string_copy(char *dest, size_t capacity, const char *src);
void to_lowercase(char *text);
struct Word *find_word(struct Word *begin,
                       struct Word *end,
                       const char *target);
```

These declarations require appropriate headers, including `<stdbool.h>`. They are suggestions, not a requirement to adopt a particular API.

Write contracts before implementations:

- `string_compare`: borrows valid NUL-terminated strings; returns negative, zero, or positive for lexical order. Callers must not depend on exactly `-1` or `1`.
- `string_copy`: source and destination do not overlap; source is a valid NUL-terminated string. Succeeds only if the entire string plus NUL fits. On failure, leaves the destination unchanged. A null destination is allowed only with zero capacity, which must fail without accessing it.
- `to_lowercase`: mutates a valid writable string in place; changes only ASCII uppercase letters.
- `find_word`: searches a valid half-open range within one array; returns a borrowed pointer to a matching entry or `NULL`. An empty range has equal valid endpoints. Null endpoints are not required to be supported.

Use explicit status values for operations with several failure causes, such as token-too-long, index-full, overflow, and I/O error. Prefer returning errors to calling `exit` deep inside reusable modules. Keep diagnostics near the command-line boundary.

Document pointer validity: sorting keeps array addresses valid but may move a different word into a formerly referenced slot. A returned entry pointer must not be retained as a permanent word identity across sorting.

## 8. Pointer-heavy requirements and exercises

The purpose is to understand pointers, not to make otherwise clear code obscure.

### Required practice

1. Traverse strings with pointers in your comparison, copy, and lowercase helpers.
2. Implement lookup using `struct Word *` traversal over `[begin, end)`.
3. Use pointer traversal in the core insertion-sort loop.
4. Pass the index by pointer to mutating functions; do not copy the entire index as a function argument.
5. Use `const` for borrowed data that a function must not change.
6. Explain the distinction between a character, a pointer to a character, and a pointer to a whole record.
7. Implement core string comparison and copying yourself. Do not use `strcmp`, `strcpy`, `strncpy`, `strtok`, `qsort`, or `bsearch` to replace the required exercises. Standard I/O, diagnostics, and other appropriate library facilities are allowed.

Array indexing remains acceptable for declarations, fixtures, straightforward initialization, and code outside these exercises. Record assignment is allowed when shifting an entire `struct Word`.

### Safety rules you must be able to explain

- A one-past-the-end pointer can be formed and compared, but never dereferenced.
- Do not form a pointer before the beginning of an array, even if you intend to compare it immediately afterward.
- In insertion sort, test whether a position is beyond the beginning before stepping backward or accessing its predecessor.
- Pointer subtraction and ordering must concern the same array object, including its one-past endpoint.
- An array parameter is adjusted to a pointer; `sizeof` on that parameter does not recover the caller's array length.
- A pointer to a local automatic object becomes invalid after that object's lifetime ends.
- String literals must not be modified.
- A null check cannot prove that an arbitrary pointer is valid.

### Optional exercises

- Write a tokenizer interface that advances a caller-owned cursor using `const char **cursor`; explain why one pointer level is insufficient for that contract.
- Provide a const lookup variant returning `const struct Word *` without casting away constness.
- Draw the addresses and contents of a small index before and after insertion sort.
- Replace the embedded array with a dynamic array and describe which operations invalidate previously returned pointers.

## 9. Algorithms and computer-science concepts

### Tokenization as a state machine

Think in terms of “between words” and “inside a word.” Describe what happens for a letter, a separator, normal EOF, and an input error in each state. Use this transition table to guide implementation and tests.

### Linear search and aggregation

Every token is a lookup key; the corresponding count is its accumulated value. State a loop invariant such as: “No entry before the current pointer matches the target.”

### Insertion sort

Before each iteration, the prefix preceding the next record is sorted. Insert that record into the prefix by shifting larger records. Handle zero and one entry without accessing nonexistent elements.

### Complexity

Let `N` be input bytes, `T` token occurrences, `U` unique words, and `L` the maximum word length. Analyze:

| Operation | Expected bound for this design |
|---|---|
| Scanning input | `O(N)` |
| One linear lookup | `O(U × L)` worst case |
| Building the index | `O(N + T × U × L)` worst case |
| Insertion sort | `O(U² × L)` worst case, including record moves |
| Storage | `O(C × L + L)` for configured entry capacity `C` |

With fixed configured limits, storage is bounded independently of input-file length. Keep `U` and capacity `C` distinct: unused array slots still occupy memory.

Discuss why a sorted array does not make lookup logarithmic unless you actually implement binary search, and why fast lookup alone does not make insertion into a sorted array cheap.

Other concepts to practice include representation invariants, separation of concerns, ownership versus borrowing, sentinel termination, preconditions/postconditions, failure atomicity, and deterministic output.

## 10. Software-engineering requirements

- Use standard C17 facilities for the required core; avoid dependencies on POSIX-only helpers such as `getline` or `strdup`.
- Compile without warnings under the recommended warning flags.
- Use include guards, self-contained headers, and `static` for private file-local functions.
- Do not include `.c` files from other `.c` files.
- Avoid writable global state; pass dependencies explicitly.
- Initialize objects before reading them. Do not inspect unused entries.
- Never use user input as a `printf` format string.
- Prefer small functions with one identifiable responsibility.
- Keep comments focused on contracts, invariants, and reasons rather than translating each statement into English.
- Do not use assertions to handle malformed input or expected capacity failures; assertions are for programmer assumptions.
- Document assumptions, build commands, usage, limits, and test commands in `README.md`.
- Use version control with small commits that correspond to working milestones.

There is no mandatory throughput target. Correctness and explainability come first. Measure before optimizing, and describe workload sizes when reporting timing results.

## 11. Testing strategy and acceptance cases

Use small C unit tests for isolated helpers and index operations, plus command-line integration tests comparing complete standard output, standard error behavior, and exit status. A shell test script is enough; no test framework is required.

| Case | Expected result |
|---|---|
| Empty input | No rows; both totals zero; status `0` |
| Whitespace/punctuation only | Same as empty input |
| `Fox FOX fox` | `fox` count `3`; one unique word |
| `The cat and the cat.` | Exact report from Section 4 |
| `z a z` without final newline | `a:1`, `z:2`; total `3` |
| `a an ant a` | Sorted `a:2`, `an:1`, `ant:1` |
| `can't abc123def` | `abc`, `can`, `def`, `t`, each once |
| Tabs, CRLF, repeated separators | Correct boundaries; no empty words |
| Embedded NUL: bytes `a`, NUL, `b` | Two words: `a`, `b` |
| UTF-8 `café` | One word: `caf` |
| Exactly 31 consecutive letters | Accepted |
| Exactly 32 consecutive letters | Status `1`; empty report output |
| Exactly 500 distinct valid words | Accepted |
| A repeated word after capacity is reached | Accepted and incremented |
| A 501st distinct word | Status `1`; empty report output |
| Missing/unreadable file | Status `1`; useful diagnostic |
| Unknown option or two input paths | Status `2`; usage diagnostic |
| `--help` | Usage on stdout; status `0` |
| Filename beginning with `-` after `--` | Opened literally |

Generate capacity fixtures with **alphabetic** spellings: `word1`, `word2`, and so on do not create distinct words under this tokenizer.

Additional unit tests must cover:

- Comparison of equal strings, empty strings, differing prefixes, and different lengths.
- Copy with exact capacity, one byte too little, empty source, and zero capacity; unchanged destination on failure.
- Lookup in an empty range, first/last entry, and absent entry.
- Sorting empty, singleton, already sorted, reverse-sorted, and mixed indexes; counts remain paired with spellings.
- Overflow using a deliberately constructed valid near-limit index, rather than reading billions of tokens. Verify that a failed update leaves it unchanged.
- Invariants after successful updates and after sorting.

Exercise read and output failures where feasible. For example, `/dev/full` on Linux can simulate a write failure, but this is not portable. Platform-specific tests or a test-only I/O abstraction can cover such paths; document unavailable coverage rather than claiming it passed.

Run sanitizer builds on representative successful and failing inputs. Sanitizers support testing; they do not prove that every execution is safe.

Useful properties for generated tests:

- Sum of printed counts equals `total_words`.
- Number of rows equals `unique_words`.
- Changing ASCII letter case does not change the report.
- Reordering complete tokens does not change the report.
- Replacing separators with other separators preserves token counts, provided token boundaries remain intact.

## 12. Build recommendation: Make first

Use a **Makefile** for the first release. It exposes the relationship between source files, object files, and linking, and is appropriately small for this project.

Your Makefile should provide:

| Target | Purpose |
|---|---|
| `all` (default) | Build `wordfreq` |
| `test` | Build and run tests; propagate any failure |
| `debug` | Build with debug information and minimal optimization |
| `sanitize` | Build and run tests with address/undefined-behavior sanitizers |
| `clean` | Remove generated build artifacts only |

Recommended variables: `CC`, `CPPFLAGS`, `CFLAGS`, `LDFLAGS`, and `LDLIBS`. Put `-Iinclude` in `CPPFLAGS`; compiler warnings in `CFLAGS`; link-only options in `LDFLAGS`; libraries in `LDLIBS`.

Recommended development flags:

```text
-std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0
```

You may add `-Werror` to your own checks once warnings are clean; do not make it a portability obstacle for every compiler environment.

Generate header dependencies with GCC's `-MMD -MP` and include the resulting dependency files. Mark non-file targets `.PHONY`. Make recipe lines normally require a literal tab.

Use separate object directories for ordinary and sanitizer builds, or explicitly rebuild when flags change: Make does not automatically recognize a changed compiler flag as a source dependency. Verify that a second unchanged build does nothing and that modifying a header rebuilds affected objects.

## 13. Manual GCC compile and link commands

These commands assume a terminal at the project root. Replace file names if your layout differs. On some systems, a command named `gcc` invokes another compiler; inspect `gcc --version` if compiler identity matters.

### One source file

```sh
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 main.c -o wordfreq
./wordfreq sample.txt
```

### Multiple sources, compile and link in one command

```sh
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude \
    src/main.c src/tokenizer.c src/word_index.c src/text_utils.c src/report.c \
    -o wordfreq
```

### Separate compilation, then linking

```sh
mkdir -p build

gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude -c src/main.c -o build/main.o
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude -c src/tokenizer.c -o build/tokenizer.o
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude -c src/word_index.c -o build/word_index.o
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude -c src/text_utils.c -o build/text_utils.o
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O0 -Iinclude -c src/report.c -o build/report.o

gcc build/main.o build/tokenizer.o build/word_index.o build/text_utils.o build/report.o -o wordfreq
```

`-c` produces an object file without linking. The final command combines object files and resolves external symbol references. Headers declare interfaces; they are not separate object files to pass to the linker. Use the compiler driver for linking so it supplies the normal C runtime setup.

### Sanitizer build

```sh
gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -g -O1 \
    -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude \
    src/main.c src/tokenizer.c src/word_index.c src/text_utils.c src/report.c \
    -o wordfreq-sanitize
./wordfreq-sanitize sample.txt
```

Sanitizer availability depends on your compiler/platform. When compiling and linking separately, include `-fsanitize=address,undefined` in both phases. Do not link the test runner's `main` together with the application's `main`; link unit tests only with the modules they test.

## 14. Optional CMake path

Once the Makefile version works, recreate the build with CMake to compare the two approaches. You do not need to maintain both from day one.

Your `CMakeLists.txt` should:

- Declare a C project and an executable with explicit source files.
- Require C17 and disable compiler-specific C language extensions.
- Attach include directories and compile options to targets.
- Apply GCC/Clang warning flags conditionally rather than assuming every compiler accepts them.
- Register test executables or scripts with CTest.
- Make sanitizer instrumentation optional and apply it to both compilation and linking.

Typical commands, after you have written that configuration:

```sh
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
```

For multi-configuration generators, select the configuration with `cmake --build build-cmake --config Debug` and `ctest --test-dir build-cmake -C Debug`. CMake generates a build system; the compiler still compiles C and the linker still combines objects.

## 15. Milestones and review checkpoints

### Milestone 1 — Contracts and basic build

Create the project structure, a working Makefile, and a short README. Write down the token rules, invariants, and ownership decisions. Compile a minimal entry point without warnings.

**Review:** Can you explain compilation versus linking and identify who owns each stream and buffer?

### Milestone 2 — String helpers

Implement pointer-based comparison, bounded copying, and lowercase conversion. Add focused unit tests.

**Done when:** edge cases pass and you can explain every pointer increment and termination condition.

### Milestone 3 — Tokenization

Read standard input and identify normalized words, including EOF without a final separator. Temporary token-printing is acceptable during development but must not remain in the final report path.

**Done when:** separators, embedded NUL, mixed case, and word-length boundaries behave as specified.

### Milestone 4 — Index updates

Add lookup, insertion, counting, capacity checks, and overflow handling.

**Done when:** duplicates never create extra entries, full-capacity repeats work, and failures preserve the index.

### Milestone 5 — Sorting and report

Implement insertion sort and the exact output format.

**Done when:** golden-output tests pass and counts remain attached to their words after sorting.

### Milestone 6 — CLI, failure paths, and release checks

Add file input and argument validation, check read/write/close failures, finish cleanup paths, and run warning/sanitizer checks where supported.

**Done when:** required acceptance tests pass, unavailable fault-injection coverage is documented, and a clean checkout can be built and tested using the README.

For each review, share the relevant code or diff, the command you ran, observed versus expected behavior, and your specific uncertainty. Ask for diagnosis and hints before a replacement implementation when you want to preserve the learning challenge.

## 16. Stretch goals, in a useful order

1. **Dynamic index capacity:** grow a heap array, check allocation-size overflow, preserve the original allocation on failed `realloc`, and free it exactly once. Explain pointer invalidation after growth.
2. **Variable-length words:** allocate owned spellings; define ownership transfer, partial-insertion cleanup, and destruction contracts.
3. **Frequency order and top K:** add an explicit mode sorting by descending count with alphabetical ties. Compare full sorting with a heap-based selection algorithm.
4. **Full concordance:** record each occurrence's 1-based line and byte-column start. Define CRLF handling and byte versus character positions before implementing it. Compare dynamic occurrence arrays and linked lists.
5. **Faster lookup:** implement a hash table and collision handling, then compare against linear search on repeat-heavy and mostly-unique workloads.
6. **Alternative ordered structures:** investigate binary search in a sorted array or a binary search tree; explain insertion costs and worst-case unbalanced-tree behavior.
7. **Streaming performance:** switch from `fgetc` to block reads while preserving exactly the same output and boundary behavior.
8. **Unicode support:** create a separate specification for decoding, normalization, case folding, and word boundaries; do not extend the ASCII version by treating arbitrary high bytes as letters.

Change one major concern at a time. Preserve existing tests unless a deliberate specification revision changes their expected behavior.

## 17. First-release definition of done

- All required input, tokenization, indexing, sorting, and output contracts are implemented.
- Boundary and failure behavior is explicit and tested to the extent described above.
- Required pointer exercises are present and explainable.
- The program builds without the recommended compiler warnings.
- Available sanitizer checks report no issues on the test suite.
- The Makefile supports repeatable builds and tests.
- The README enables another learner to build, run, and understand the limits of the program.
- You can explain the main invariants, worst-case complexity, ownership rules, and why your pointer operations stay within valid bounds.

## 18. Terminology: frequency

**Frequency** means how often something occurs. In this project, a word's frequency is **the number of times that word appears in the input**, after applying the tokenization and lowercase-normalization rules. This is also called its **absolute frequency** or **occurrence count**, and it is the value stored in `count`.

For example, in `the cat and the cat`, there are five word occurrences:

| Word | Frequency (count) |
|---|---|
| `and` | 1 |
| `cat` | 2 |
| `the` | 2 |

There are **5 total word occurrences** but only **3 distinct words**. The sum of their frequencies is therefore 5.

You may also encounter the term **relative frequency**: a word's count divided by the total number of word occurrences. Here, the relative frequency of `cat` is `2 / 5 = 0.4`, or **40%**. The denominator is the total occurrence count, not the number of distinct words.

The required first release reports absolute frequencies only. Relative frequencies are optional; for empty input, the ratio is undefined because the denominator is zero, so any extension must define how to display that case without dividing by zero.
