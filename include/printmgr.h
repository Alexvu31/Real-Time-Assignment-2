
#ifndef PRINTMGR_H
#define PRINTMGR_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>

#define MAX_PAGES 100
#define MIN_PRIORITY 1
#define MAX_PRIORITY 5

#define PRINTER_A 'A'
#define PRINTER_B 'B'

#define PROCESSING_TIME 250000000L

// Individual print job
typedef struct
{
    int jobId;
    char printer;
    int pages;
    int priority;
    time_t submissionTime;
} PrintJob;

// Linked-list node for priority queue
typedef struct JobNode
{
    PrintJob job;
    struct JobNode *next;
} JobNode;

typedef enum PrinterStatus{
	Running,
	Paused,
	Shutdown
}PrinterStatus;
// Individual printer information
typedef struct
{
    char name;
    JobNode *queue;

    int queueSize;
    int completedJobs;

    PrinterStatus status;

    int currentJobId;
    int pagesPrinted;

    pthread_t thread;
    pthread_mutex_t mutex;
    pthread_cond_t condition;

} Printer;

// Overall print manager
typedef struct
{
    Printer printerA;
    Printer printerB;

    int nextJobId;
    int shutdown;

    pthread_mutex_t jobIdMutex;

} PrintManager;

// Function declarations

static void processCommand(PrintManager *manager, char *command);

void initializeManager(PrintManager *manager);

void *printerWorker(void *arg);

int submitJob(PrintManager *manager, char printer,
              int pages, int priority);

int cancelJob(PrintManager *manager, int jobId);

void pausePrinter(Printer *printer);

void resumePrinter(Printer *printer);

void displayStatus(PrintManager *manager);

void displayHelp(void);

void cleanupManager(PrintManager *manager);

int enqueueJob(Printer *printer, PrintJob job);

int dequeueJob(Printer *printer, PrintJob *job);

int removeJob(Printer *printer, int jobId);

int findJob(Printer *printer, int jobId);

#endif
