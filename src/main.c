#include "../include/printmgr.h"

int main(int argc, char *argv[])
{

	// Validate command-line arguments
	if(argc != 1)
	{
		printf("Usage: printmgr\n");
		return EXIT_FAILURE;
	}

	printf("Starting Print Manager...\n");

	//Create main manager
	PrintManager manager;

	initializeManager(&manager);

	if (pthread_create(&manager.printerA.thread,
			NULL,
			printerWorker,
			&manager.printerA) != 0)
	{
		perror("Failed to create Printer A thread");
		cleanupManager(&manager);
		return EXIT_FAILURE;
	}

	printf("Printer A worker started. \n");

	// Start Printer B worker thread
	if (pthread_create(&manager.printerB.thread,
			NULL,
			printerWorker,
			&manager.printerB) != 0)
	{
		perror("Failed to create Printer B thread");

		pthread_mutex_lock(&manager.printerA.mutex);
		manager.printerA.running = 0;

	}
}

void initializeManager(PrintManager *manager){
	Printer *A = &manager->printerA;
	Printer *B = &manager->printerB ;

	//Initialize Printer A
    A->name = 'A';
    A->queue = NULL;
    A->queueSize = 0;
    A->completedJobs = 0;
    A->status = Running;
    A->currentJobId = 0;
    A->pagesPrinted = 0;

    //create the mutex for printer A
    pthread_mutex_init(&A->mutex, NULL);
    pthread_cond_init(&A->condition, NULL);

    manager->printerA = A;

    //initialize printer B
    B->name = 'B';
    B->queue = NULL;
    B->queueSize = 0;
    B->completedJobs = 0;
    B->status = Running;
    B->currentJobId = 0;
    B->pagesPrinted = 0;

    //create the mutex for printer B
    pthread_mutex_init(&B->mutex, NULL);
    pthread_cond_init(&B->condition, NULL);
    manager->printerB = B;

    manager->nextJobId = 1000;
    manager->shutdown = 0;

    pthread_mutex_init(&manager->jobIdMutex, NULL);
    return;
}

