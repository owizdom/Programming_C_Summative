/*
 * Project: Multi-threaded Document Search and Analysis System
 * Author:  Wisdom Okechukwu
 *
 * What it does: searches text files for a keyword, ignoring upper and lower case.
 * Every file gets its own thread (POSIX threads). Each thread counts the lines, counts
 * the keyword, remembers the matching line numbers and writes its own report file.
 * Main waits for all the threads with pthread_join and then prints a summary.
 *
 * All the functions are in document_analyzer.h. This file only has main().
 */

#include "document_analyzer.h"

int main(int argc, char *argv[])
{
    struct ThreadData **data;   /* one struct ThreadData for each file */
    int fileCount;
    int failed;
    int i;

    /* argv[1] is the keyword, argv[2] and the rest are the files */
    if (argc < 3 || argv[1][0] == '\0')
    {
        printf("Usage: ./document_analyzer <keyword> <file1> [file2 ...]\n");
        return 1;
    }

    fileCount = argc - 2;

    printf("===== MULTI-THREADED DOCUMENT ANALYZER =====\n\n");
    printf("Search Keyword: %s\n", argv[1]);
    printf("Number of Input Files: %d\n\n", fileCount);

    data = malloc(fileCount * sizeof(struct ThreadData *));
    if (data == NULL)
    {
        printf("ERROR: out of memory\n");
        return 1;
    }

    for (i = 0; i < fileCount; i++)
    {
        data[i] = initThreadData(i + 1, argv[i + 2], argv[1]);
        if (data[i] == NULL)
        {
            printf("ERROR: out of memory\n");
            freeThreadData(data, i);
            return 1;
        }
    }

    /* one thread for each file, all started before we wait for any of them */
    for (i = 0; i < fileCount; i++)
    {
        if (pthread_create(&data[i]->thread, NULL, processFile, data[i]) == 0)
        {
            data[i]->created = 1;
            printf("[Main] Created thread %d for %s\n", data[i]->threadNumber, data[i]->fileName);
        }
        else
        {
            printf("[Main] ERROR: could not create thread %d for %s\n",
                   data[i]->threadNumber, data[i]->fileName);
        }
    }

    /* wait for every thread that was created */
    for (i = 0; i < fileCount; i++)
    {
        if (data[i]->created)
        {
            pthread_join(data[i]->thread, NULL);
        }
    }

    failed = displayResults(data, fileCount);
    freeThreadData(data, fileCount);

    if (failed > 0)
    {
        return 1;
    }
    return 0;
}
