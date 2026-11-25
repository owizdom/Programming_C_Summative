/*
 * document_analyzer.h
 * The includes, the constants, the struct and every function of the Multi-threaded
 * Document Search and Analysis System. main() is in document_analyzer.c.
 */

#ifndef DOCUMENT_ANALYZER_H
#define DOCUMENT_ANALYZER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <pthread.h>

/* Constants */
#define LINE_SIZE 4096         /* biggest line we read from a file, with the end of string */
#define REPORT_NAME_SIZE 256   /* the name of a report file, with the end of string */
#define ERROR_SIZE 100         /* the reason a file failed, with the end of string */
#define START_CAPACITY 10      /* how many line numbers the array holds at first */

/* The three ways a file can end */
#define STATUS_COMPLETED 1
#define STATUS_CANNOT_OPEN 2   /* the input file could not be opened */
#define STATUS_FAILED 3        /* any other failure, the reason is in error */

/*
 * Everything one thread needs and everything it finds. Main makes one of these for each
 * file, and each thread writes only to its own, so the threads never share data.
 * lineNumbers holds the numbers of the matching lines, so matchingLines is also how many
 * of its places are used.
 */
struct ThreadData
{
    int threadNumber;                    /* 1, 2, 3 ... in the order of the files */
    char *fileName;                      /* the input file, as typed on the command line */
    char *keyword;                       /* the word to search for */
    char reportName[REPORT_NAME_SIZE];   /* the report file this thread writes */
    int totalLines;
    int totalOccurrences;
    int matchingLines;
    int *lineNumbers;                    /* allocated with realloc, grows when it is full */
    int lineCapacity;                    /* how many numbers fit before lineNumbers must grow */
    int status;                          /* one of the STATUS_ values */
    char error[ERROR_SIZE];              /* the reason, when the status is not completed */
    pthread_t thread;                    /* the thread that works on this file */
    int created;                         /* 1 once pthread_create worked, so main joins it */
};

/* ------------------------------------------------------------------ */
/* Searching a line                                                   */
/* ------------------------------------------------------------------ */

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

/* Counts how many times the keyword is in the line, ignoring upper/lower case.
   After a match the search goes on after the end of it, so "aa" is found twice in "aaaa". */
int countOccurrences(const char *line, const char *keyword)
{
    char lowerLine[LINE_SIZE];
    char lowerKeyword[LINE_SIZE];
    char *found;
    int keywordLength = (int)strlen(keyword);
    int count = 0;

    /* a keyword that does not fit in a line can never match */
    if (keywordLength >= LINE_SIZE)
    {
        return 0;
    }

    toLowerText(line, lowerLine);
    toLowerText(keyword, lowerKeyword);

    found = strstr(lowerLine, lowerKeyword);
    while (found != NULL)
    {
        count++;
        found = strstr(found + keywordLength, lowerKeyword);
    }
    return count;
}

/* ------------------------------------------------------------------ */
/* One thread's data                                                  */
/* ------------------------------------------------------------------ */

/* Builds the report name: the file name without its folder and without its last
   extension, then _report.txt. "docs/notes.txt" gives "notes_report.txt". */
void makeReportName(const char *fileName, char *reportName, int size)
{
    const char *start = fileName;
    const char *slash = strrchr(fileName, '/');
    const char *dot;
    int length;

    if (slash != NULL)
    {
        start = slash + 1;
    }

    dot = strrchr(start, '.');
    if (dot != NULL)
    {
        length = (int)(dot - start);
    }
    else
    {
        length = (int)strlen(start);
    }

    /* %.*s prints only the first length characters of start */
    snprintf(reportName, size, "%.*s_report.txt", length, start);
}

/* Allocates the data of one thread and fills it in. Returns NULL if memory runs out. */
struct ThreadData *initThreadData(int threadNumber, char *fileName, char *keyword)
{
    struct ThreadData *data = malloc(sizeof(struct ThreadData));

    if (data == NULL)
    {
        return NULL;
    }

    data->threadNumber = threadNumber;
    data->fileName = fileName;
    data->keyword = keyword;
    makeReportName(fileName, data->reportName, REPORT_NAME_SIZE);
    data->totalLines = 0;
    data->totalOccurrences = 0;
    data->matchingLines = 0;
    data->lineNumbers = NULL;
    data->lineCapacity = 0;
    data->created = 0;

    /* a file counts as failed until its thread finishes, so this is what stays if
       pthread_create does not work */
    data->status = STATUS_FAILED;
    strcpy(data->error, "thread not created");
    return data;
}

/* Frees the data of the first count threads, then the array that held them. */
void freeThreadData(struct ThreadData **data, int count)
{
    int i;

    for (i = 0; i < count; i++)
    {
        free(data[i]->lineNumbers);
        free(data[i]);
    }
    free(data);
}

/* ------------------------------------------------------------------ */
/* What a thread does with its file                                   */
/* ------------------------------------------------------------------ */

/* Stores the number of a matching line. When the array is full it grows: realloc with
   a NULL pointer works like malloc, so the first call makes the array.
   Returns 0 if memory runs out, the old numbers are kept. */
int addLineNumber(struct ThreadData *data, int lineNumber)
{
    int *bigger;
    int newCapacity;

    if (data->matchingLines == data->lineCapacity)
    {
        if (data->lineCapacity == 0)
        {
            newCapacity = START_CAPACITY;
        }
        else
        {
            newCapacity = data->lineCapacity * 2;
        }

        bigger = realloc(data->lineNumbers, newCapacity * sizeof(int));
        if (bigger == NULL)
        {
            return 0;
        }
        data->lineNumbers = bigger;
        data->lineCapacity = newCapacity;
    }

    data->lineNumbers[data->matchingLines] = lineNumber;
    data->matchingLines++;
    return 1;
}

/* Reads the file line by line with fgets and fills in the counts of the data.
   Returns 0 if memory ran out while storing line numbers, 1 otherwise. */
int searchLines(FILE *file, struct ThreadData *data)
{
    char line[LINE_SIZE];
    int found;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        data->totalLines++;

        found = countOccurrences(line, data->keyword);
        if (found > 0)
        {
            data->totalOccurrences += found;
            if (!addLineNumber(data, data->totalLines))
            {
                return 0;
            }
        }
    }
    return 1;
}

/* Writes the report file of one thread. Returns 0 if the file cannot be written. */
int writeReport(struct ThreadData *data)
{
    FILE *report = fopen(data->reportName, "w");
    int i;

    if (report == NULL)
    {
        return 0;
    }

    fprintf(report, "===== DOCUMENT ANALYSIS REPORT =====\n");
    fprintf(report, "Input File: %s\n", data->fileName);
    fprintf(report, "Search Keyword: %s\n", data->keyword);
    fprintf(report, "Total Lines Processed: %d\n", data->totalLines);
    fprintf(report, "Total Keyword Occurrences: %d\n", data->totalOccurrences);
    fprintf(report, "Number of Matching Lines: %d\n", data->matchingLines);

    fprintf(report, "Matching Line Numbers: ");
    if (data->matchingLines == 0)
    {
        fprintf(report, "None");
    }
    for (i = 0; i < data->matchingLines; i++)
    {
        if (i > 0)
        {
            fprintf(report, ", ");
        }
        fprintf(report, "%d", data->lineNumbers[i]);
    }
    fprintf(report, "\n");

    if (data->status == STATUS_CANNOT_OPEN)
    {
        fprintf(report, "Processing Status: FAILED: cannot open input file\n");
    }
    else if (data->status == STATUS_FAILED)
    {
        fprintf(report, "Processing Status: FAILED: %s\n", data->error);
    }
    else if (data->totalOccurrences > 0)
    {
        fprintf(report, "Processing Status: SUCCESS\n");
    }
    else
    {
        fprintf(report, "Processing Status: SUCCESS (keyword not found)\n");
    }

    /* the text is only really written when the file is closed, so a full disk shows here */
    if (fclose(report) != 0)
    {
        return 0;
    }
    return 1;
}

/* The function every thread runs. It searches one file and writes its report.
   pthreads gives the argument as a void pointer, so it is turned back into a
   struct ThreadData pointer once, here at the top. */
void *processFile(void *arg)
{
    struct ThreadData *data = (struct ThreadData *)arg;
    FILE *file;

    printf("[Thread %d] Processing %s ...\n", data->threadNumber, data->fileName);

    file = fopen(data->fileName, "r");
    if (file == NULL)
    {
        printf("[Thread %d] ERROR: cannot open %s\n", data->threadNumber, data->fileName);
        data->status = STATUS_CANNOT_OPEN;
        strcpy(data->error, "cannot open file");
    }
    else
    {
        if (searchLines(file, data))
        {
            data->status = STATUS_COMPLETED;
        }
        else
        {
            printf("[Thread %d] ERROR: out of memory while reading %s\n",
                   data->threadNumber, data->fileName);
            data->status = STATUS_FAILED;
            strcpy(data->error, "out of memory");
        }
        fclose(file);
    }

    /* a file that could not be opened still gets a report, with the FAILED status */
    if (!writeReport(data))
    {
        printf("[Thread %d] ERROR: cannot write report %s\n", data->threadNumber, data->reportName);
        data->status = STATUS_FAILED;
        strcpy(data->error, "cannot write report");
    }
    else if (data->status == STATUS_COMPLETED)
    {
        printf("[Thread %d] Successfully processed %s\n", data->threadNumber, data->fileName);
    }

    return NULL;
}

/* ------------------------------------------------------------------ */
/* The summary                                                        */
/* ------------------------------------------------------------------ */

/* Prints the processing summary of all the files. Returns how many files failed. */
int displayResults(struct ThreadData **data, int fileCount)
{
    int failed = 0;
    int i;

    printf("\n===== PROCESSING SUMMARY =====\n\n");

    for (i = 0; i < fileCount; i++)
    {
        if (data[i]->status == STATUS_COMPLETED)
        {
            printf("%s: Completed\n", data[i]->fileName);
        }
        else
        {
            printf("%s: Failed (%s)\n", data[i]->fileName, data[i]->error);
            failed++;
        }
    }

    printf("\nAll processing tasks completed.\n");
    if (failed == 0)
    {
        printf("Reports generated successfully.\n");
    }
    else
    {
        printf("%d of %d files failed. Check the reports for details.\n", failed, fileCount);
    }
    return failed;
}

#endif
