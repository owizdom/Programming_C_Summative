# Project 3: Student Academic Records and Performance Analytics System in C

A menu-driven C program that keeps the academic records of any number of students. It registers, updates and deletes students, adds courses and marks, searches and sorts the records, prints academic reports, and saves everything to a text file that is loaded again at the next start.

## Files

- [`student_records.c`](student_records.c): the header comment and `main`, which loads the records, runs the menu with a `switch`, then saves and frees everything.
- [`student_records.h`](student_records.h): the two structures and every other function.
- [`students.txt`](students.txt): sample records for 8 students in 4 programmes, one of them with no courses.
- [`sample_run/output.txt`](sample_run/output.txt): a real run on Ubuntu 24.04, typed from [`sample_run/input.txt`](sample_run/input.txt).

## How to run

```
gcc -Wall -Wextra -pedantic -std=c99 *.c -o student_records
./student_records
```

Run it from this folder so it finds `students.txt`.

## Structure definitions and relationships

```c
struct Course {
    char code[10];
    char name[50];
    double marks;
    double maxMarks;
};

struct Student {
    int id;
    char firstName[30];
    char lastName[30];
    char programme[50];
    int year;
    int courseCount;
    struct Course *courses;
};
```

Each `struct Student` owns its own array of `struct Course`, with `courseCount` saying how many it holds. `main` owns the array of students, `struct Student *students`, with `count` saying how many there are. So the program is a dynamic list of students, and each student points to a dynamic list of courses.

## Pointer usage

- `students` is a pointer to the first student in a block of memory, and `students[i]` reaches student `i`.
- Functions that only read or change one student take `struct Student *student` and use `student->id`, `student->courses[j].marks` and so on.
- Functions that can change the size of the list (`registerStudent`, `deleteStudent`, `loadStudents`) take `struct Student **students` and `int *count`. `realloc` can move the list, so these functions need the address of the caller's pointer to store the new one.
- Search, sort, display and report functions take the list as `const struct Student *` when they must not change it.

## Dynamic memory allocation and deallocation

- The first student is created with `malloc(sizeof(struct Student))`. Each new student after that grows the list by one with `realloc` (`addStudent`).
- The first course of a student is created with `malloc`, and later courses grow that student's array with `realloc` (`addCourseToStudent`).
- Deleting a student frees that student's course array, moves the later students down by one, and shrinks the list with `realloc`. Deleting the last student frees the list and sets it to `NULL`.
- Every `malloc` and `realloc` result is checked. If memory runs out the program prints `ERROR: out of memory` and the operation stops without losing the old data.
- On exit `freeStudents` frees every course array and then the student list. Valgrind reports all heap blocks freed.

## Searching and sorting algorithms

- Searching is a linear search in `searchStudents`. It walks the list once and prints every match. By ID it matches the number exactly. By name it matches when the typed text is inside the first name or the last name, ignoring capital letters. By programme it matches when the text is inside the programme name, also ignoring capitals.
- Sorting is a bubble sort in `sortStudents`. It makes `count - 1` passes over the list. In each pass it compares every pair of neighbours and swaps them when they are in the wrong order, so the last place is settled after each pass. `mustSwap` decides the order for the chosen key: ID ascending, name (last name then first name, A to Z), average from high to low with students who have no courses last, or programme A to Z. A bubble sort only swaps when the order is wrong, so equal students keep their earlier order. `qsort` is not used.

## File handling implementation

- `saveStudents` writes `students.txt` as plain text: one `S|id|first|last|programme|year|courseCount` line per student, followed by that many `C|code|name|marks|maxMarks` lines.
- `loadStudents` runs at start. It reads the file line by line, splits each line at `|`, rebuilds each student with `addStudent` and each of that student's courses with `addCourseToStudent`. So the dynamic arrays are rebuilt in memory exactly as they were saved.
- A missing file prints `No data file found, starting with no records.` A bad line prints `WARNING: skipped bad line N` and loading continues. If the file cannot be written, the program prints `ERROR: cannot write students.txt` and keeps running.
- Records are saved with menu option 12 and again automatically on exit.

## Academic performance calculations

- A student's average is total marks divided by total maximum marks, times 100. A student with no courses shows `N/A` and is never divided by zero.
- A course is passed when its marks are at least half of its maximum. The program checks `marks * 2 >= maxMarks`, so a mark of exactly 50% always counts as a pass.
- A student passes overall when their total marks are at least half of their total maximum marks.
- The overall average is the mean of the averages of the students who have courses.
- The average per course is the mean percentage of every student who took that course code.
- The report also prints the totals, the highest and lowest averages, the number of students passing and failing, the course results, and the number of students in each programme.

## Error handling and testing

- Student IDs must be whole numbers from 1 to 999999 and must not repeat. Years must be 1 to 6. Names, programmes and course details must not be empty.
- Maximum marks must be above 0 and at most 1000, and marks must be between 0 and the maximum. A course code cannot be added twice to the same student.
- Updating, deleting or viewing a student who does not exist prints `ERROR: Student <id> not found`.
- An invalid menu choice prints `ERROR: Invalid choice` and the menu comes back. Each bad field cancels that operation without changing any record.
- Deleting asks for confirmation first. The end of input is treated as Exit, so the program always saves and frees its memory.
- Testing: the program was compiled with `gcc -Wall -Wextra -Werror -pedantic -std=c99` on Ubuntu 24.04 and with clang on macOS, with no warnings. It was run through every menu option and every error message above, a save followed by a fresh start to check that the data loads back, and valgrind with no leaks and no memory errors.

## Sample run

[`sample_run/output.txt`](sample_run/output.txt) shows two real runs. In the first run the program loads 8 students, registers Ivan Petrov, rejects a duplicate ID, a year of 9 and marks of 120 out of 100, then adds two courses. It also views, updates and searches records, sorts by name, average and programme, prints the report, deletes a student, cancels a delete, and rejects an unknown ID and an invalid menu choice before saving and exiting. The second run starts again and loads Ivan's updated programme, year and marks from `students.txt`.
