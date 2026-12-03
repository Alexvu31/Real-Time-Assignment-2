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
		manager.printerA.status = Running;
		pthread_cond_broadcast(&manager.printerA.condition);
		pthread_mutex_unlock(&manager.printerA.mutex);

		pthread_join(manager.printerA.thread, NULL);

		cleanupManager(&manager);
		return EXIT_FAILURE;

	}

	printf("Printer B worker started. \n");

	if(runResourceManager(&manager) == -1)
	{
		fprintf(stderr, "Failed to start resource manager.\n");
	}

	//stop both printer threads
	pthread_mutex_lock(&manager.printerA.mutex);
	manager.printerA.status = Paused;
	pthread_cond_broadcast(&manager.printerA.condition);
	pthread_mutex_unlock(&manager.printerA.mutex);

	pthread_mutex_lock(&manager.printerB.mutex);
	manager.printerB.status = Paused;
	pthread_cond_broadcast(&manager.printerB.condition);
	pthread_mutex_unlock(&manager.printerB.mutex);

	//wait or both worker threads to finish#include "../include/printmgr.h"
	pthread_join(manager.printerA.thread, NULL);
	pthread_join(manager.printerB.thread, NULL);

	//Release resources
	cleanupManager(&manager);

	printf("Print Manager shut down successfully.\n");

	return EXIT_SUCCESS;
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

    manager->nextJobId = 1000;
    manager->shutdown = 0;

    pthread_mutex_init(&manager->jobIdMutex, NULL);
    return;
}


void cleanupManager(PrintManager *manager){
	Printer* printerA = &manager->printerA;
	Printer* printerB = &manager->printerB;
	pthread_mutex_t* mutexA =&printerA->mutex;
	pthread_mutex_t* mutexB =&printerB->mutex;
	pthread_mutex_destroy(&manager->jobIdMutex);
	pthread_mutex_destroy(mutexA);
	pthread_mutex_destroy(mutexB);
}

void displayStatus(PrintManager *manager){
	Printer* printerA = &manager->printerA;
	Printer* printerB = &manager->printerB;
	const char* status[] = { "Running", "Paused", "Shutdown" };
	printf("Print Manager Status\n");
	printf("Printer-A\n");
	printf("Status %s\n",status[printerA->status]);
	printf("Queue size: %d\n", printerA->queueSize);
	printf("Completed Jobs: %d\n",printerA->completedJobs);
	printf("Printer-B\n");
	printf("Status %s\n",status[printerB->status]);
	printf("Queue size: %d\n", printerB->queueSize);
	printf("Completed Jobs: %d\n",printerB->completedJobs);
}
