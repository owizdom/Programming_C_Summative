# Project 5: Multi-threaded Document Search and Analysis System in C

A C program that searches several text files at the same time with POSIX threads. Each file gets its own thread. The thread counts the lines, the keyword occurrences and the matching lines, notes the matching line numbers, and writes its own report file. The main program then prints a summary of every file.

## Files

- [`document_analyzer.c`](document_analyzer.c): the header comment and `main`, which checks the arguments, creates one thread per file, joins them and prints the summary.
- [`document_analyzer.h`](document_analyzer.h): `struct ThreadData` and every other function.
- [`document1.txt`](document1.txt), [`document2.txt`](document2.txt), [`document3.txt`](document3.txt): sample documents on IoT, smart cities and embedded systems.
- [`sample_run/output.txt`](sample_run/output.txt): the terminal output of three real runs on Ubuntu 24.04.
- [`sample_run/document1_report.txt`](sample_run/document1_report.txt), [`document2_report.txt`](sample_run/document2_report.txt), [`document3_report.txt`](sample_run/document3_report.txt): the reports of the first run.

## How to run

```
gcc -Wall -Wextra -pedantic -std=c99 -pthread *.c -o document_analyzer
./document_analyzer "IoT" document1.txt document2.txt document3.txt
```

The first argument is the keyword and the rest are the files. Each report is written to the current folder as `<file name>_report.txt`.

## Multi-threaded processing

- `main` makes one `struct ThreadData` per file with `initThreadData`. The struct carries the file name, the keyword, the thread number and the report name to the thread, and the thread writes its results back into the same struct.
- `main` starts every thread with `pthread_create(&data[i]->thread, NULL, processFile, data[i])` before waiting for any of them, so the files are processed at the same time. It prints `[Main] Created thread N for <file>` for each one.
- `main` then calls `pthread_join` for every thread that was created. Only after all of them have finished does it read the results.
- Each thread writes only to its own struct and its own report file. The threads share no writable data, so no mutex is needed.

## Document searching and analysis

- `processFile` is the function every thread runs. It opens its file and reads it line by line with `fgets`.
- `countOccurrences` makes lower-case copies of the line and the keyword and counts the matches with `strstr`. So `IoT`, `iot` and `IOT` all match. After each match the search continues after its end, so matches never overlap.
- A line with at least one match is a matching line. Its number is stored in `lineNumbers`, an array that starts at 10 places and doubles with `realloc` when it is full.

## Report generation

`writeReport` writes the brief's seven fields:

```
===== DOCUMENT ANALYSIS REPORT =====
Input File: document1.txt
Search Keyword: IoT
Total Lines Processed: 24
Total Keyword Occurrences: 11
Number of Matching Lines: 10
Matching Line Numbers: 3, 4, 5, 6, 8, 9, 15, 16, 17, 24
Processing Status: SUCCESS
```

The status is `SUCCESS`, `SUCCESS (keyword not found)` or `FAILED: cannot open input file`.

## Thread status monitoring

Each thread prints `[Thread N] Processing <file> ...` when it starts, and then either `[Thread N] Successfully processed <file>` or `[Thread N] ERROR: ...`. After the joins, `displayResults` prints `<file>: Completed` or `<file>: Failed (<reason>)` for every file. It ends with `Reports generated successfully.` or `N of M files failed.` The order of the thread lines changes from run to run, because the threads really run at the same time.

## File handling and error management

- Fewer than two arguments, or an empty keyword, prints the usage line and exits with code 1 before any thread starts.
- A missing or unreadable input file prints an ERROR line from its thread. It still gets a report with `FAILED: cannot open input file`, and the other files carry on.
- If a report cannot be written, the thread prints `[Thread N] ERROR: cannot write report <name>` and the file is marked `Failed (cannot write report)`.
- If the keyword is in none of the lines, the report shows 0 occurrences, `Matching Line Numbers: None` and `SUCCESS (keyword not found)`. An empty file counts as 0 lines.
- If `pthread_create` fails, `main` prints `[Main] ERROR: could not create thread N for <file>`, marks that file as failed and does not join it.
- Every `malloc` and `realloc` result is checked, and every struct and line-number array is freed at the end.
- The exit code is 0 when every file completed and 1 when any file failed.
- Testing: compiled with `gcc -Wall -Wextra -Werror -pedantic -std=c99 -pthread` on Ubuntu 24.04 and with clang on macOS, with no warnings. The tests covered mixed-case keywords, 3 matches on one line, missing files, empty files, an unwritable folder and 10 files at once. Valgrind found no memory errors and helgrind found no data races.

## Sample run

[`sample_run/output.txt`](sample_run/output.txt) shows three runs:
- The keyword `IoT` across the three documents gives 11, 5 and 1 occurrences.
- The keyword `iot` with `document3.txt` and a `missing.txt` that does not exist. The missing file fails with its own FAILED report, the other completes, and the exit code is 1.
- Running with only a keyword prints the usage line.
