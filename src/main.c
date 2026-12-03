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
