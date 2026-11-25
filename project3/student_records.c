/*
 * Project: Student Academic Records and Performance Analytics System
 * Author:  Wisdom Okechukwu
 *
 * What it does: keeps the academic records of any number of students in
 * memory. You can register, view, update and delete students, add courses and
 * marks, search, sort, and print a performance report. The records are loaded
 * from students.txt when the program starts and saved when you exit.
 *
 * How to compile:
 *   gcc -Wall -Wextra -pedantic -std=c99 *.c -o student_records
 *
 * All the functions are in student_records.h. This file only has main().
 */

#include "student_records.h"

int main(void)
{
    struct Student *students = NULL; /* the list of students, grows with realloc */
    int count = 0;                   /* how many students are in the list */
    int choice = -1;

    loadStudents(&students, &count);

    while (choice != 0)
    {
        choice = readMenuChoice();

        switch (choice)
        {
        case 1:
            registerStudent(&students, &count);
            break;
        case 2:
            displayAllStudents(students, count);
            break;
        case 3:
            viewStudent(students, count);
            break;
        case 4:
            updateStudent(students, count);
            break;
        case 5:
            deleteStudent(&students, &count);
            break;
        case 6:
            addCourse(students, count);
            break;
        case 7:
            updateCourseMarks(students, count);
            break;
        case 8:
            displayPerformance(students, count);
            break;
        case 9:
            searchStudents(students, count);
            break;
        case 10:
            sortMenu(students, count);
            break;
        case 11:
            generateReport(students, count);
            break;
        case 12:
            saveStudents(students, count);
            break;
        default:
            /* 0 means exit, -1 means a bad choice that was already reported */
            break;
        }
    }

    saveStudents(students, count);
    freeStudents(students, count);
    return 0;
}
