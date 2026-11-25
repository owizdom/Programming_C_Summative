/*
 * student_records.h
 * The includes, the constants, the two structs and every function of the
 * Student Academic Records program. main() is in student_records.c.
 */

#ifndef STUDENT_RECORDS_H
#define STUDENT_RECORDS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Constants */
#define DATA_FILE "students.txt"
#define LINE_SIZE 256        /* biggest line we read, input or file */
#define CODE_SIZE 10         /* course code, with the end of string */
#define COURSE_NAME_SIZE 50
#define NAME_SIZE 30         /* first name and last name */
#define PROGRAMME_SIZE 50
#define MAX_ID 999999
#define MAX_YEAR 6
#define MAX_MAX_MARKS 1000   /* biggest allowed maximum marks */
#define PASS_PERCENT 50.0
#define MAX_FIELDS 8         /* most fields we split from one file line */

/* One course of one student. */
struct Course
{
    char code[CODE_SIZE];
    char name[COURSE_NAME_SIZE];
    double marks;
    double maxMarks;
};

/* One student. courses points to an array with courseCount courses. */
struct Student
{
    int id;
    char firstName[NAME_SIZE];
    char lastName[NAME_SIZE];
    char programme[PROGRAMME_SIZE];
    int year;
    int courseCount;
    struct Course *courses;
};

/* ------------------------------------------------------------------ */
/* Reading and checking input                                         */
/* ------------------------------------------------------------------ */

/* Cuts the newline (and carriage return) off the end of a text. */
void removeNewline(char *text)
{
    int length = (int)strlen(text);

    while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r'))
    {
        text[length - 1] = '\0';
        length--;
    }
}

/* Reads one line with fgets. Returns 0 at the end of the input, 1 otherwise. */
int readLine(FILE *file, char *buffer, int size)
{
    int ch;

    if (fgets(buffer, size, file) == NULL)
    {
        return 0;
    }

    /* no newline means the line was longer than the buffer: throw the rest away */
    if (strchr(buffer, '\n') == NULL)
    {
        ch = getc(file);
        while (ch != '\n' && ch != EOF)
        {
            ch = getc(file);
        }
    }

    removeNewline(buffer);
    return 1;
}

/* Turns a text into a whole number with strtol. Returns 0 if the whole text is not a number. */
int parseWholeNumber(const char *text, long *number)
{
    char *end;

    *number = strtol(text, &end, 10);
    if (end == text || *end != '\0')
    {
        return 0;
    }
    return 1;
}

/* Turns a text into a double with strtod. Returns 0 if the whole text is not a number. */
int parseDecimal(const char *text, double *number)
{
    char *end;

    *number = strtod(text, &end);
    if (end == text || *end != '\0')
    {
        return 0;
    }
    return 1;
}

/* Checks a text: not empty, no '|' and it fits in an array of this size. */
int isGoodText(const char *text, int size)
{
    if (text[0] == '\0')
    {
        return 0;
    }
    if (strchr(text, '|') != NULL)
    {
        return 0;
    }
    if ((int)strlen(text) >= size)
    {
        return 0;
    }
    return 1;
}

/* Checks the maximum marks of a course: above 0 and at most 1000. A nan fails too. */
int isGoodMaxMarks(double maxMarks)
{
    return maxMarks > 0 && maxMarks <= MAX_MAX_MARKS;
}

/* Checks the marks of a course: from 0 up to the maximum. A nan fails too. */
int isGoodMarks(double marks, double maxMarks)
{
    return marks >= 0 && marks <= maxMarks;
}

/* Asks for a text and validates it. Returns 0 on a bad text (with an ERROR) or at the end of input. */
int askText(const char *prompt, const char *label, char *result, int size)
{
    char line[LINE_SIZE];

    printf("%s", prompt);
    if (!readLine(stdin, line, sizeof(line)))
    {
        return 0;
    }
    if (!isGoodText(line, size))
    {
        printf("ERROR: %s must not be empty, must not contain '|' and must have at most %d characters\n",
               label, size - 1);
        return 0;
    }
    strcpy(result, line);
    return 1;
}

/* Asks for a whole number between min and max. Returns 0 on a bad number (with an ERROR) or at the end of input. */
int askWholeNumber(const char *prompt, const char *label, int min, int max, int *result)
{
    char line[LINE_SIZE];
    long number;

    printf("%s", prompt);
    if (!readLine(stdin, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseWholeNumber(line, &number) || number < min || number > max)
    {
        printf("ERROR: %s must be a whole number from %d to %d\n", label, min, max);
        return 0;
    }
    *result = (int)number;
    return 1;
}

/* Asks for a number with decimals. Returns 0 on a bad number (with an ERROR) or at the end of input. */
int askDecimal(const char *prompt, const char *label, double *result)
{
    char line[LINE_SIZE];

    printf("%s", prompt);
    if (!readLine(stdin, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseDecimal(line, result))
    {
        printf("ERROR: %s must be a number\n", label);
        return 0;
    }
    return 1;
}

/* Asks a y/n question. Sets yes to 1 for y or Y. Returns 0 at the end of input. */
int askConfirm(const char *prompt, int *yes)
{
    char line[LINE_SIZE];

    printf("%s", prompt);
    if (!readLine(stdin, line, sizeof(line)))
    {
        return 0;
    }
    *yes = (line[0] == 'y' || line[0] == 'Y') && line[1] == '\0';
    return 1;
}

/* Shows the menu, reads the choice. Returns 0 for exit (or end of input), -1 for a bad choice, else 1 to 12. */
int readMenuChoice(void)
{
    char line[LINE_SIZE];
    long number;

    printf("\n===== STUDENT ACADEMIC RECORDS SYSTEM =====\n");
    printf(" 1. Register student\n");
    printf(" 2. Display all students\n");
    printf(" 3. View student details\n");
    printf(" 4. Update student information\n");
    printf(" 5. Delete student\n");
    printf(" 6. Add course to student\n");
    printf(" 7. Update course marks\n");
    printf(" 8. Display student performance\n");
    printf(" 9. Search students\n");
    printf("10. Sort students\n");
    printf("11. Academic performance report\n");
    printf("12. Save records\n");
    printf(" 0. Exit\n");
    printf("Enter your choice: ");

    if (!readLine(stdin, line, sizeof(line)))
    {
        return 0;
    }
    if (!parseWholeNumber(line, &number) || number < 0 || number > 12)
    {
        printf("ERROR: Invalid choice\n");
        return -1;
    }
    return (int)number;
}

/* ------------------------------------------------------------------ */
/* Small helpers                                                      */
/* ------------------------------------------------------------------ */

/* Looks for a student id in the list. Returns its position, or -1 if it is not there. */
int findStudentIndex(const struct Student *students, int count, int id)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (students[i].id == id)
        {
            return i;
        }
    }
    return -1;
}

/* Looks for a course code in one student. Returns its position, or -1 if it is not there. */
int findCourseIndex(const struct Student *student, const char *code)
{
    int i;

    for (i = 0; i < student->courseCount; i++)
    {
        if (strcmp(student->courses[i].code, code) == 0)
        {
            return i;
        }
    }
    return -1;
}

/* Copies a text into result in lower case. */
void toLowerText(const char *text, char *result)
{
    int i = 0;

    while (text[i] != '\0')
    {
        result[i] = (char)tolower((unsigned char)text[i]);
        i++;
    }
    result[i] = '\0';
}

/* Compares two texts ignoring upper/lower case. Negative, 0 or positive like strcmp. */
int compareText(const char *a, const char *b)
{
    int i = 0;
    int x;
    int y;

    while (a[i] != '\0' && b[i] != '\0')
    {
        x = tolower((unsigned char)a[i]);
        y = tolower((unsigned char)b[i]);
        if (x != y)
        {
            return x - y;
        }
        i++;
    }
    return tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
}

/* Returns 1 if part is inside text, ignoring upper/lower case. */
int containsText(const char *text, const char *part)
{
    char lowerText[LINE_SIZE];
    char lowerPart[LINE_SIZE];

    toLowerText(text, lowerText);
    toLowerText(part, lowerPart);
    return strstr(lowerText, lowerPart) != NULL;
}

/* Percentage of one course: marks / max marks * 100. */
double coursePercent(const struct Course *course)
{
    return course->marks * 100.0 / course->maxMarks;
}

/* Returns 1 when the course is passed: marks are at least half of the maximum.
   We compare marks * 2 with max marks, so no rounding from a division can change the answer. */
int coursePassed(const struct Course *course)
{
    return course->marks * 2 >= course->maxMarks;
}

/* ------------------------------------------------------------------ */
/* Averages                                                           */
/* ------------------------------------------------------------------ */

/* Student average = sum of marks / sum of max marks * 100. Returns 0 if there are no courses (no division). */
int calculateAverage(const struct Student *student, double *average)
{
    double totalMarks = 0;
    double totalMax = 0;
    int i;

    if (student->courseCount == 0)
    {
        return 0;
    }
    for (i = 0; i < student->courseCount; i++)
    {
        totalMarks = totalMarks + student->courses[i].marks;
        totalMax = totalMax + student->courses[i].maxMarks;
    }
    *average = totalMarks * 100.0 / totalMax;
    return 1;
}

/* Returns 1 when the student passes overall: total marks are at least half of total max marks.
   Call it only for a student who has courses. */
int studentPassed(const struct Student *student)
{
    double totalMarks = 0;
    double totalMax = 0;
    int i;

    for (i = 0; i < student->courseCount; i++)
    {
        totalMarks = totalMarks + student->courses[i].marks;
        totalMax = totalMax + student->courses[i].maxMarks;
    }
    return totalMarks * 2 >= totalMax;
}

/* Writes the average as "xx.xx%" or "N/A" into text. */
void formatAverage(const struct Student *student, char *text, int size)
{
    double average;

    if (calculateAverage(student, &average))
    {
        snprintf(text, size, "%.2f%%", average);
    }
    else
    {
        snprintf(text, size, "N/A");
    }
}

/* ------------------------------------------------------------------ */
/* Adding records in memory                                           */
/* ------------------------------------------------------------------ */

/* Adds one student at the end of the list. The first student is allocated with malloc,
   later ones grow the list with realloc (which may move it). Returns 0 if memory runs out. */
int addStudent(struct Student **students, int *count, int id, const char *firstName,
               const char *lastName, const char *programme, int year)
{
    struct Student *bigger;
    struct Student *list;
    struct Student *newStudent;

    if (*count == 0)
    {
        bigger = malloc(sizeof(struct Student));
    }
    else
    {
        bigger = realloc(*students, (*count + 1) * sizeof(struct Student));
    }
    if (bigger == NULL)
    {
        printf("ERROR: out of memory\n");
        return 0;
    }
    *students = bigger;

    list = *students;
    newStudent = &list[*count];
    newStudent->id = id;
    strcpy(newStudent->firstName, firstName);
    strcpy(newStudent->lastName, lastName);
    strcpy(newStudent->programme, programme);
    newStudent->year = year;
    newStudent->courseCount = 0;
    newStudent->courses = NULL;
    (*count)++;
    return 1;
}

/* Adds one course to a student. The first course is allocated with malloc,
   later ones grow the array with realloc. Returns 0 if memory runs out. */
int addCourseToStudent(struct Student *student, const char *code, const char *name,
                       double marks, double maxMarks)
{
    struct Course *bigger;
    struct Course *newCourse;

    if (student->courseCount == 0)
    {
        bigger = malloc(sizeof(struct Course));
    }
    else
    {
        bigger = realloc(student->courses, (student->courseCount + 1) * sizeof(struct Course));
    }
    if (bigger == NULL)
    {
        printf("ERROR: out of memory\n");
        return 0;
    }
    student->courses = bigger;

    newCourse = &student->courses[student->courseCount];
    strcpy(newCourse->code, code);
    strcpy(newCourse->name, name);
    newCourse->marks = marks;
    newCourse->maxMarks = maxMarks;
    student->courseCount++;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Student operations                                                 */
/* ------------------------------------------------------------------ */

/* Menu 1: asks for the details of a new student and registers it. */
void registerStudent(struct Student **students, int *count)
{
    int id;
    int year;
    char firstName[NAME_SIZE];
    char lastName[NAME_SIZE];
    char programme[PROGRAMME_SIZE];

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    if (findStudentIndex(*students, *count, id) != -1)
    {
        printf("ERROR: Student ID %d already exists\n", id);
        return;
    }
    if (!askText("First name: ", "First name", firstName, NAME_SIZE))
    {
        return;
    }
    if (!askText("Last name: ", "Last name", lastName, NAME_SIZE))
    {
        return;
    }
    if (!askText("Programme: ", "Programme", programme, PROGRAMME_SIZE))
    {
        return;
    }
    if (!askWholeNumber("Year of study (1-6): ", "Year", 1, MAX_YEAR, &year))
    {
        return;
    }

    if (addStudent(students, count, id, firstName, lastName, programme, year))
    {
        printf("Student %d registered.\n", id);
    }
}

/* Prints the column titles of the student table. */
void printStudentHeader(void)
{
    printf("%-7s %-24s %-20s %4s %7s %9s\n", "ID", "Name", "Programme", "Year", "Courses", "Average");
}

/* Prints one row of the student table. */
void printStudentRow(const struct Student *student)
{
    char fullName[2 * NAME_SIZE + 2];
    char average[16];

    snprintf(fullName, sizeof(fullName), "%s %s", student->firstName, student->lastName);
    formatAverage(student, average, sizeof(average));
    printf("%-7d %-24s %-20s %4d %7d %9s\n", student->id, fullName, student->programme,
           student->year, student->courseCount, average);
}

/* Menu 2 (and after a sort): prints every student. */
void displayAllStudents(const struct Student *students, int count)
{
    int i;

    if (count == 0)
    {
        printf("No students registered.\n");
        return;
    }
    printStudentHeader();
    for (i = 0; i < count; i++)
    {
        printStudentRow(&students[i]);
    }
}

/* Menu 3: shows all the details of one student, with the courses. */
void viewStudent(const struct Student *students, int count)
{
    int id;
    int index;
    const struct Student *student;
    char average[16];
    int i;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(students, count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }

    student = &students[index];
    formatAverage(student, average, sizeof(average));
    printf("Student ID: %d\n", student->id);
    printf("Name: %s %s\n", student->firstName, student->lastName);
    printf("Programme: %s\n", student->programme);
    printf("Year: %d\n", student->year);
    printf("Courses registered: %d\n", student->courseCount);
    for (i = 0; i < student->courseCount; i++)
    {
        printf("  %-9s %-24s %.2f/%.2f\n", student->courses[i].code, student->courses[i].name,
               student->courses[i].marks, student->courses[i].maxMarks);
    }
    printf("Average: %s\n", average);
}

/* Menu 4: replaces the name, programme and year of a student. Nothing changes if one answer is bad. */
void updateStudent(struct Student *students, int count)
{
    int id;
    int index;
    int year;
    char firstName[NAME_SIZE];
    char lastName[NAME_SIZE];
    char programme[PROGRAMME_SIZE];
    struct Student *student;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(students, count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }
    if (!askText("New first name: ", "First name", firstName, NAME_SIZE))
    {
        return;
    }
    if (!askText("New last name: ", "Last name", lastName, NAME_SIZE))
    {
        return;
    }
    if (!askText("New programme: ", "Programme", programme, PROGRAMME_SIZE))
    {
        return;
    }
    if (!askWholeNumber("New year of study (1-6): ", "Year", 1, MAX_YEAR, &year))
    {
        return;
    }

    student = &students[index];
    strcpy(student->firstName, firstName);
    strcpy(student->lastName, lastName);
    strcpy(student->programme, programme);
    student->year = year;
    printf("Student %d updated.\n", id);
}

/* Menu 5: deletes a student after a y/n question and shrinks the list with realloc. */
void deleteStudent(struct Student **students, int *count)
{
    int id;
    int index;
    int yes;
    int i;
    struct Student *smaller;
    struct Student *list;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(*students, *count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }
    if (!askConfirm("Delete this student? (y/n): ", &yes))
    {
        return;
    }
    if (!yes)
    {
        printf("Cancelled.\n");
        return;
    }

    list = *students;
    free(list[index].courses);
    for (i = index; i < *count - 1; i++)
    {
        list[i] = list[i + 1];
    }
    (*count)--;

    if (*count == 0)
    {
        free(*students);
        *students = NULL;
    }
    else
    {
        smaller = realloc(*students, *count * sizeof(struct Student));
        if (smaller != NULL)
        {
            *students = smaller;
        }
    }
    printf("Student %d deleted.\n", id);
}

/* ------------------------------------------------------------------ */
/* Course operations                                                  */
/* ------------------------------------------------------------------ */

/* Menu 6: adds a course with marks to a student. */
void addCourse(struct Student *students, int count)
{
    int id;
    int index;
    char code[CODE_SIZE];
    char name[COURSE_NAME_SIZE];
    double marks;
    double maxMarks;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(students, count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }
    if (!askText("Course code: ", "Course code", code, CODE_SIZE))
    {
        return;
    }
    if (findCourseIndex(&students[index], code) != -1)
    {
        printf("ERROR: Course %s already registered\n", code);
        return;
    }
    if (!askText("Course name: ", "Course name", name, COURSE_NAME_SIZE))
    {
        return;
    }
    if (!askDecimal("Marks obtained: ", "Marks", &marks))
    {
        return;
    }
    if (!askDecimal("Maximum marks: ", "Maximum marks", &maxMarks))
    {
        return;
    }
    if (!isGoodMaxMarks(maxMarks))
    {
        printf("ERROR: Maximum marks must be above 0 and at most %d\n", MAX_MAX_MARKS);
        return;
    }
    if (!isGoodMarks(marks, maxMarks))
    {
        printf("ERROR: Marks must be between 0 and %.2f\n", maxMarks);
        return;
    }

    if (addCourseToStudent(&students[index], code, name, marks, maxMarks))
    {
        printf("Course %s added to student %d.\n", code, id);
    }
}

/* Menu 7: changes the marks of one course of a student. */
void updateCourseMarks(struct Student *students, int count)
{
    int id;
    int index;
    int courseIndex;
    char code[CODE_SIZE];
    double marks;
    struct Course *course;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(students, count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }
    if (!askText("Course code: ", "Course code", code, CODE_SIZE))
    {
        return;
    }
    courseIndex = findCourseIndex(&students[index], code);
    if (courseIndex == -1)
    {
        printf("ERROR: Course %s not found\n", code);
        return;
    }
    if (!askDecimal("New marks: ", "Marks", &marks))
    {
        return;
    }

    course = &students[index].courses[courseIndex];
    if (!isGoodMarks(marks, course->maxMarks))
    {
        printf("ERROR: Marks must be between 0 and %.2f\n", course->maxMarks);
        return;
    }
    course->marks = marks;
    printf("Marks updated.\n");
}

/* Menu 8: shows every course of a student with PASS or FAIL, then the overall average. */
void displayPerformance(const struct Student *students, int count)
{
    int id;
    int index;
    const struct Student *student;
    const struct Course *course;
    char marksText[40];
    double average;
    int i;

    if (!askWholeNumber("Student ID: ", "Student ID", 1, MAX_ID, &id))
    {
        return;
    }
    index = findStudentIndex(students, count, id);
    if (index == -1)
    {
        printf("ERROR: Student %d not found\n", id);
        return;
    }

    student = &students[index];
    printf("Performance of %s %s (ID %d)\n", student->firstName, student->lastName, student->id);
    for (i = 0; i < student->courseCount; i++)
    {
        course = &student->courses[i];
        snprintf(marksText, sizeof(marksText), "%.2f/%.2f", course->marks, course->maxMarks);
        printf("  %-9s %-24s %-16s %7.2f%%  %s\n", course->code, course->name, marksText,
               coursePercent(course), coursePassed(course) ? "PASS" : "FAIL");
    }
    if (calculateAverage(student, &average))
    {
        printf("Overall average: %.2f%%\n", average);
    }
    else
    {
        printf("Overall average: N/A (no courses registered)\n");
    }
}

/* ------------------------------------------------------------------ */
/* Searching                                                          */
/* ------------------------------------------------------------------ */

/* Menu 9: linear search by ID, by name or by programme. Prints the matching rows. */
void searchStudents(const struct Student *students, int count)
{
    int type;
    int matches = 0;
    int i;
    int found;
    int id = 0;
    long number;
    char value[PROGRAMME_SIZE];

    if (!askWholeNumber("Search by 1 = ID, 2 = name, 3 = programme: ", "Search type", 1, 3, &type))
    {
        return;
    }
    if (!askText("Search value: ", "Search value", value, PROGRAMME_SIZE))
    {
        return;
    }
    if (type == 1)
    {
        if (!parseWholeNumber(value, &number))
        {
            printf("ERROR: Student ID must be a whole number\n");
            return;
        }
        id = (int)number;
    }

    for (i = 0; i < count; i++)
    {
        if (type == 1)
        {
            found = students[i].id == id;
        }
        else if (type == 2)
        {
            found = containsText(students[i].firstName, value) || containsText(students[i].lastName, value);
        }
        else
        {
            found = containsText(students[i].programme, value);
        }

        if (found)
        {
            if (matches == 0)
            {
                printStudentHeader();
            }
            printStudentRow(&students[i]);
            matches++;
        }
    }

    if (matches == 0)
    {
        printf("No matching students found.\n");
    }
    else
    {
        printf("%d match(es) found.\n", matches);
    }
}

/* ------------------------------------------------------------------ */
/* Sorting                                                            */
/* ------------------------------------------------------------------ */

/* Says if a must go after b for this key (1 ID, 2 name, 3 average, 4 programme). Equal students stay in place. */
int mustSwap(const struct Student *a, const struct Student *b, int key)
{
    double averageA;
    double averageB;
    int hasA;
    int hasB;
    int result;

    if (key == 1)
    {
        return a->id > b->id;
    }
    if (key == 2)
    {
        result = compareText(a->lastName, b->lastName);
        if (result == 0)
        {
            result = compareText(a->firstName, b->firstName);
        }
        return result > 0;
    }
    if (key == 3)
    {
        hasA = calculateAverage(a, &averageA);
        hasB = calculateAverage(b, &averageB);
        if (!hasA && hasB)
        {
            return 1; /* a has no courses, so it goes last */
        }
        if (hasA && hasB)
        {
            return averageA < averageB; /* high to low */
        }
        return 0;
    }
    return compareText(a->programme, b->programme) > 0;
}

/* Bubble sort of the students for the given key. */
void sortStudents(struct Student *students, int count, int key)
{
    struct Student temp;
    int pass;
    int i;

    for (pass = 0; pass < count - 1; pass++)
    {
        for (i = 0; i < count - 1 - pass; i++)
        {
            if (mustSwap(&students[i], &students[i + 1], key))
            {
                temp = students[i];
                students[i] = students[i + 1];
                students[i + 1] = temp;
            }
        }
    }
}

/* Menu 10: asks for the sort key, sorts the list, then displays it. */
void sortMenu(struct Student *students, int count)
{
    int key;

    if (!askWholeNumber("Sort by 1 = ID, 2 = name, 3 = average, 4 = programme: ", "Sort key", 1, 4, &key))
    {
        return;
    }
    sortStudents(students, count, key);
    displayAllStudents(students, count);
}

/* ------------------------------------------------------------------ */
/* Report                                                             */
/* ------------------------------------------------------------------ */

/* Returns 1 if this course code appears for the first time at this position (so we print it once). */
int isFirstOfCode(const struct Student *students, int studentIndex, int courseIndex)
{
    const char *code = students[studentIndex].courses[courseIndex].code;
    int i;
    int j;

    for (i = 0; i <= studentIndex; i++)
    {
        for (j = 0; j < students[i].courseCount; j++)
        {
            if (i == studentIndex && j == courseIndex)
            {
                return 1;
            }
            if (strcmp(students[i].courses[j].code, code) == 0)
            {
                return 0;
            }
        }
    }
    return 1;
}

/* Average of one course code across all students: the mean of each student's percentage. */
double courseAverage(const struct Student *students, int count, const char *code)
{
    double total = 0;
    int number = 0;
    int i;
    int j;

    for (i = 0; i < count; i++)
    {
        for (j = 0; j < students[i].courseCount; j++)
        {
            if (strcmp(students[i].courses[j].code, code) == 0)
            {
                total = total + coursePercent(&students[i].courses[j]);
                number++;
            }
        }
    }
    return total / number;
}

/* Counts how many students are in a programme. */
int countProgramme(const struct Student *students, int count, const char *programme)
{
    int total = 0;
    int i;

    for (i = 0; i < count; i++)
    {
        if (strcmp(students[i].programme, programme) == 0)
        {
            total++;
        }
    }
    return total;
}

/* Menu 11: prints the academic performance report. */
void generateReport(const struct Student *students, int count)
{
    int totalCourses = 0;
    int coursesPassed = 0;
    int coursesFailed = 0;
    int withCourses = 0;
    int passing = 0;
    int failing = 0;
    double sumOfAverages = 0;
    double average;
    const struct Student *highest = NULL;
    const struct Student *lowest = NULL;
    double highestAverage = 0;
    double lowestAverage = 0;
    int i;
    int j;

    if (count == 0)
    {
        printf("No students registered.\n");
        return;
    }

    for (i = 0; i < count; i++)
    {
        totalCourses = totalCourses + students[i].courseCount;
        for (j = 0; j < students[i].courseCount; j++)
        {
            if (coursePassed(&students[i].courses[j]))
            {
                coursesPassed++;
            }
            else
            {
                coursesFailed++;
            }
        }

        if (calculateAverage(&students[i], &average))
        {
            withCourses++;
            sumOfAverages = sumOfAverages + average;
            if (studentPassed(&students[i]))
            {
                passing++;
            }
            else
            {
                failing++;
            }
            if (highest == NULL || average > highestAverage)
            {
                highest = &students[i];
                highestAverage = average;
            }
            if (lowest == NULL || average < lowestAverage)
            {
                lowest = &students[i];
                lowestAverage = average;
            }
        }
    }

    printf("Total students: %d\n", count);
    printf("Total courses registered: %d\n", totalCourses);
    if (withCourses == 0)
    {
        printf("Overall average: N/A\n");
        printf("Highest average: N/A\n");
        printf("Lowest average: N/A\n");
    }
    else
    {
        printf("Overall average: %.2f%%\n", sumOfAverages / withCourses);
        printf("Highest average: %s %s (ID %d) %.2f%%\n", highest->firstName, highest->lastName,
               highest->id, highestAverage);
        printf("Lowest average: %s %s (ID %d) %.2f%%\n", lowest->firstName, lowest->lastName,
               lowest->id, lowestAverage);
    }
    printf("Students passing: %d\n", passing);
    printf("Students failing: %d\n", failing);
    printf("Students with no courses: %d\n", count - withCourses);
    printf("Course results: %d passed, %d failed\n", coursesPassed, coursesFailed);

    printf("Average per course:\n");
    for (i = 0; i < count; i++)
    {
        for (j = 0; j < students[i].courseCount; j++)
        {
            if (isFirstOfCode(students, i, j))
            {
                printf("  %s %s: %.2f%%\n", students[i].courses[j].code, students[i].courses[j].name,
                       courseAverage(students, count, students[i].courses[j].code));
            }
        }
    }

    printf("Students per programme:\n");
    for (i = 0; i < count; i++)
    {
        /* print each programme once: skip it if an earlier student has the same one */
        for (j = 0; j < i; j++)
        {
            if (strcmp(students[j].programme, students[i].programme) == 0)
            {
                break;
            }
        }
        if (j == i)
        {
            printf("  %s: %d\n", students[i].programme, countProgramme(students, count, students[i].programme));
        }
    }
}

/* ------------------------------------------------------------------ */
/* Files                                                              */
/* ------------------------------------------------------------------ */

/* Writes all students and their courses to students.txt. Returns 0 if the file cannot be written. */
int saveStudents(const struct Student *students, int count)
{
    FILE *file;
    int i;
    int j;

    file = fopen(DATA_FILE, "w");
    if (file == NULL)
    {
        printf("ERROR: cannot write %s\n", DATA_FILE);
        return 0;
    }

    for (i = 0; i < count; i++)
    {
        fprintf(file, "S|%d|%s|%s|%s|%d|%d\n", students[i].id, students[i].firstName,
                students[i].lastName, students[i].programme, students[i].year, students[i].courseCount);
        for (j = 0; j < students[i].courseCount; j++)
        {
            fprintf(file, "C|%s|%s|%.10g|%.10g\n", students[i].courses[j].code, students[i].courses[j].name,
                    students[i].courses[j].marks, students[i].courses[j].maxMarks);
        }
    }

    if (fclose(file) != 0)
    {
        printf("ERROR: cannot write %s\n", DATA_FILE);
        return 0;
    }
    printf("Records saved to %s\n", DATA_FILE);
    return 1;
}

/* Splits a line at every '|' (the '|' becomes an end of string). Returns the number of fields. */
int splitLine(char *line, char *fields[], int maxFields)
{
    int number = 0;
    char *p = line;

    fields[number] = p;
    number++;
    while (*p != '\0')
    {
        if (*p == '|' && number < maxFields)
        {
            *p = '\0';
            fields[number] = p + 1;
            number++;
        }
        p++;
    }
    return number;
}

/* Reads one "S" line of the file and adds the student. Returns 0 if the line is bad. */
int loadStudentLine(char *fields[], struct Student **students, int *count, int *declared)
{
    long id;
    long year;
    long courses;

    if (!parseWholeNumber(fields[1], &id) || id < 1 || id > MAX_ID)
    {
        return 0;
    }
    if (findStudentIndex(*students, *count, (int)id) != -1)
    {
        return 0;
    }
    if (!isGoodText(fields[2], NAME_SIZE) || !isGoodText(fields[3], NAME_SIZE)
        || !isGoodText(fields[4], PROGRAMME_SIZE))
    {
        return 0;
    }
    if (!parseWholeNumber(fields[5], &year) || year < 1 || year > MAX_YEAR)
    {
        return 0;
    }
    if (!parseWholeNumber(fields[6], &courses) || courses < 0)
    {
        return 0;
    }

    if (!addStudent(students, count, (int)id, fields[2], fields[3], fields[4], (int)year))
    {
        return 0;
    }
    *declared = (int)courses;
    return 1;
}

/* Reads one "C" line of the file and adds the course to the last student. Returns 0 if the line is bad. */
int loadCourseLine(char *fields[], struct Student *student)
{
    double marks;
    double maxMarks;

    if (!isGoodText(fields[1], CODE_SIZE) || !isGoodText(fields[2], COURSE_NAME_SIZE))
    {
        return 0;
    }
    if (findCourseIndex(student, fields[1]) != -1)
    {
        return 0;
    }
    if (!parseDecimal(fields[3], &marks) || !parseDecimal(fields[4], &maxMarks))
    {
        return 0;
    }
    if (!isGoodMaxMarks(maxMarks) || !isGoodMarks(marks, maxMarks))
    {
        return 0;
    }
    return addCourseToStudent(student, fields[1], fields[2], marks, maxMarks);
}

/* Loads students.txt at the start. Bad lines are skipped with a warning. */
void loadStudents(struct Student **students, int *count)
{
    FILE *file;
    struct Student *list;
    char line[LINE_SIZE];
    char *fields[MAX_FIELDS];
    int fieldCount;
    int lineNumber = 0;
    int declared = 0;  /* how many C lines the last good S line promised */
    int added = 0;     /* how many C lines we have added to it */
    int good;

    file = fopen(DATA_FILE, "r");
    if (file == NULL)
    {
        printf("No data file found, starting with no records.\n");
        return;
    }

    while (readLine(file, line, sizeof(line)))
    {
        lineNumber++;
        if (line[0] == '\0')
        {
            continue;
        }

        fieldCount = splitLine(line, fields, MAX_FIELDS);
        good = 0;
        if (strcmp(fields[0], "S") == 0 && fieldCount == 7)
        {
            declared = 0;
            added = 0;
            good = loadStudentLine(fields, students, count, &declared);
        }
        else if (strcmp(fields[0], "C") == 0 && fieldCount == 5 && *count > 0 && added < declared)
        {
            list = *students;
            good = loadCourseLine(fields, &list[*count - 1]);
            if (good)
            {
                added++;
            }
        }

        if (!good)
        {
            printf("WARNING: skipped bad line %d\n", lineNumber);
        }
    }

    fclose(file);
    printf("Loaded %d records from %s.\n", *count, DATA_FILE);
}

/* Frees the course arrays and then the student array. */
void freeStudents(struct Student *students, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        free(students[i].courses);
    }
    free(students);
}

#endif
