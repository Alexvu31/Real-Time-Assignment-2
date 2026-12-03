#include "../include/printmgr.h"

#include <sys/iofunc.h>
#include <sys/resmgr.h>
#include <sys/dispatch.h>
#include <sys/stat.h>

typedef struct
{
	iofunc_attr_t attr;

	int isHelp;

	PrintManager *manager;

	char readBuffer[1024];
	int readLength;

} DeviceAttr;

static int io_read_handler(
		resmgr_context_t *ctp,
		io_read_t *msg,
		iofunc_ocb_t *ocb)
{
	int status;

	DeviceAttr *device = (DeviceAttr *)ocb->attr;

	//Verify read permissions
	status = iofunc_read_verify(ctp, msg, ocb, NULL);

	if (status != EOK)
		return status;

	// Help device
	if (device->isHelp)
	{
		snprintf(device->readBuffer,
				sizeof(device->readBuffer),
				"Print Manager Resource Manager\n"
				"Commands:\n"
				"submit <printer> <pages> <priority>\n"
				"pause <printer>\n"
				"resume <printer>\n"
				"cancel <jobId>\n"
				"stats\n"
				"reset\n"
				"quit\n");
	}
	else
	{
		PrintManager *manager = device->manager;

		Printer *A = &manager->printerA;
		Printer *B = &manager->printerB;

		pthread_mutex_lock(&A->mutex);

		const char* status[] = { "Running", "Paused", "Shutdown" };
		int aQueue = A->queueSize;
		int aCompleted = A->completedJobs;
		PrinterStatus aRunning = A->status;

		        pthread_mutex_unlock(&A->mutex);

		        pthread_mutex_lock(&B->mutex);

		        int bQueue = B->queueSize;
		        int bCompleted = B->completedJobs;
		        PrinterStatus bRunning = B->status;

		        pthread_mutex_unlock(&B->mutex);

		        snprintf(device->readBuffer,
		                 sizeof(device->readBuffer),

		                 "Print Manager Status\n"

		                 "Printer-A\n"
		                 " Status: %s\n"
		                 " Queue Size: %d\n"
		                 " Completed Jobs: %d\n"

		                 "Printer-B\n"
		                 " Status: %s\n"
		                 " Queue Size: %d\n"
		                 " Completed Jobs: %d\n",

						 status[aRunning],
		                 aQueue,
		                 aCompleted,

		                status[bRunning],

		                 bQueue,
		                 bCompleted);
		    }

	device->readLength = strlen(device->readBuffer);

	//Determine bytes
	int remaining = device->readLength - ocb->offset;

	    int nbytes = _IO_READ_GET_NBYTES(msg);

	    if (remaining <= 0)
	        nbytes = 0;
	    else if (nbytes > remaining)
	        nbytes = remaining;

	    // Return the data
	    if (nbytes > 0)
	    {
	        SETIOV(ctp->iov,
	               device->readBuffer + ocb->offset,
	               nbytes);

	        ocb->offset += nbytes;
	    }

	    _IO_SET_READ_NBYTES(ctp, nbytes);

	    return _RESMGR_NPARTS(nbytes > 0 ? 1 : 0);
	}


static int cancelQueuedJob(PrintManager *manager, int jobId)
{
    Printer *printers[2] = {
        &manager->printerA,
        &manager->printerB
    };

    for (int i = 0; i < 2; i++)
    {
        Printer *printer = printers[i];

        pthread_mutex_lock(&printer->mutex);

        // Check whether the job is currently printing
        if (printer->currentJobId == jobId)
        {
            pthread_mutex_unlock(&printer->mutex);
            return 2;
        }

        // Search the waiting queue
        JobNode **current = &printer->queue;

        while (*current != NULL)
        {
            if ((*current)->job.jobId == jobId)
            {
                JobNode *temp = *current;

                *current = temp->next;

                free(temp);

                printer->queueSize--;

                pthread_mutex_unlock(&printer->mutex);

                return 1;
            }

            current = &(*current)->next;
        }

        pthread_mutex_unlock(&printer->mutex);
    }

    return 0;
	}

static void processCommand(PrintManager *manager, char *command)
{
		char printer;
		char extra;
		int pages;
		int priority;
		int jobId;

		//Submit
		if (strncmp(command, "submit", 6) == 0)
		{
			if (sscanf(command, "submit %c %d %d %c",
					&printer, &pages, &priority, &extra) != 3)
			{
				printf("Error: Invalid submit command.\n");
				return;
			}

			submitJob(manager, printer,pages, priority);

			if (printer != 'A' && printer != 'B')
			{
				printf("Error: Invalid printer.\n");
				return;
			}

			if (pages < 1 || pages > 100)
			{
				printf("Error: pages must be within 1-100.\n");
				return;
			}

			if (priority < 1 || priority > 5)
			{
				printf("Error: priority must be within 1-5.\n");
				return;
			}

			//Generate a unique job ID
			pthread_mutex_lock(&manager->jobIdMutex);

			jobId = manager->nextJobId++;

			pthread_mutex_unlock(&manager->jobIdMutex);

			PrintJob job;

			job.jobId = jobId;
			job.printer = printer;
			job.pages = pages;
			job.priority = priority;
			job.submissionTime = time(NULL);

			Printer *target = (printer == 'A') ?
					&manager->printerA :
					&manager->printerB;

			if (enqueueJob(target, job) == 0)
			{
				printf("Job %d queued for Printer -%c\n"
						,jobId, printer);
			}
			else
			{
				printf("Error: unable to queue job.\n");
			}

			return;
			}

		// PAUSE
		if (strncmp(command, "pause", 5) == 0)
		{
			if (sscanf(command, "pause %c %c",
					&printer, &extra) != 1)
			{
				printf("Error: Invalid pause command.\n");
				return;
			}

			pausePrinter(printer);

			if (printer != 'A' && printer != 'B')
			{
				printf("Error: Invalid printer.\n");
				return;
			}

			Printer *target = (printer == 'A') ?
					&manager->printerA :
					&manager->printerB;

			pthread_mutex_lock(&target->mutex);

			target->status = Paused;

			pthread_mutex_unlock(&target->mutex);

			printf("Printer-%c paused.\n,", printer);
			return;
		}

		// RESUME
		    if (strncmp(command, "resume", 6) == 0)
		    {
		        if (sscanf(command, "resume %c %c",
		                   &printer, &extra) != 1)
		        {
		            printf("Error: Invalid resume command.\n");
		            return;
		        }

		        resumePrinter(printer);

		        if (printer != 'A' && printer != 'B')
		        {
		            printf("Error: Invalid printer.\n");
		            return;
		        }

		        Printer *target = (printer == 'A') ?
		                          &manager->printerA :
		                          &manager->printerB;

		        pthread_mutex_lock(&target->mutex);

		        target->status = Running;

		        pthread_cond_broadcast(&target->condition);

		        pthread_mutex_unlock(&target->mutex);

		        printf("Printer-%c resumed.\n", printer);
		        return;
		    }

		    // CANCEL
		    if (strncmp(command, "cancel", 6) == 0)
		    {
		        if (sscanf(command, "cancel %d %c",
		                   &jobId, &extra) != 1)
		        {
		            printf("Error: Invalid cancel command.\n");
		            return;
		        }

		        cancelJob(manager, jobId);

		        int result = cancelQueuedJob(manager, jobId);

		        if (result == 1)
		        {
		            printf("Job %d cancelled successfully.\n", jobId);
		        }
		        else if (result == 2)
		        {
		            printf("Cannot cancel running job.\n");
		        }
		        else
		        {
		            printf("Job %d doesn't exist.\n", jobId);
		        }

		        return;
		    }

		    // STATS
		    if (strcmp(command, "stats") == 0)
		    {
		        displayStatus(manager);
		        return;
		    }

		    // RESET STATISTICS
		    if (strcmp(command, "reset") == 0)
		    {
		        pthread_mutex_lock(&manager->printerA.mutex);
		        manager->printerA.completedJobs = 0;
		        pthread_mutex_unlock(&manager->printerA.mutex);

		        pthread_mutex_lock(&manager->printerB.mutex);
		        manager->printerB.completedJobs = 0;
		        pthread_mutex_unlock(&manager->printerB.mutex);

		        printf("Print statistics reset.\n");
		        return;
		    }

		    // QUIT
		    if (strcmp(command, "quit") == 0)
		    {
		        printf("Shutting down Print Manager...\n");

		        manager->shutdown = 1;

		        return;
		    }

		    // INVALID COMMAND
		    printf("Error: '%s' is not a valid command.\n", command);
		}



	static int io_write_handler(
	    resmgr_context_t *ctp,
	    io_write_t *msg,
	    iofunc_ocb_t *ocb)
	{
	    DeviceAttr *device = (DeviceAttr *)ocb->attr;

	    // Help device is read-only
	    if (device->isHelp)
	    {
	        return EROFS;
	    }

	    // Verify write permissions
	    int status = iofunc_write_verify(ctp, msg, ocb, NULL);

	    if (status != EOK)
	        return status;

	    // Get the number of bytes being written
	    int nbytes = _IO_WRITE_GET_NBYTES(msg);

	    if (nbytes <= 0)
	        return EOK;

	    if (nbytes >= 256)
	        return EMSGSIZE;

	    char command[256];

	    // Read command data from the client
	    int received = resmgr_msgread(
	        ctp,
	        command,
	        nbytes,
	        sizeof(msg->i)
	    );

	    if (received != nbytes)
	        return EIO;

	    command[nbytes] = '\0';

	    // Remove newline from echo command
	    command[strcspn(command, "\r\n")] = '\0';

	    // Process the command
	    processCommand(device->manager, command);

	    // Tell QNX how many bytes were processed
	    _IO_SET_WRITE_NBYTES(ctp, nbytes);

	    return EOK;
	}


	int runResourceManager(PrintManager *manager)
	{
	    dispatch_t *dpp;
	    dispatch_context_t *ctp;

	    resmgr_attr_t resmgrAttributes;

	    resmgr_connect_funcs_t connectFunctions;
	    resmgr_io_funcs_t ioFunctions;

	    int printDeviceId;
	    int helpDeviceId;

	    // Initialize device structures
	    DeviceAttr printDevice;
	    DeviceAttr helpDevice;

	    memset(&printDevice, 0, sizeof(printDevice));
	    memset(&helpDevice, 0, sizeof(helpDevice));

	    printDevice.isHelp = 0;
	    printDevice.manager = manager;

	    helpDevice.isHelp = 1;
	    helpDevice.manager = manager;

	    // Create dispatch structure
	    dpp = dispatch_create();

	    if (dpp == NULL)
	    {
	        perror("dispatch_create");
	        return -1;
	    }

	    // Initialize resource manager attributes
	    memset(&resmgrAttributes, 0, sizeof(resmgrAttributes));

	    resmgrAttributes.nparts_max = 1;
	    resmgrAttributes.msg_max_size = 2048;

	    // Initialize default connection and I/O functions
	    iofunc_func_init(
	        _RESMGR_CONNECT_NFUNCS,
	        &connectFunctions,
	        _RESMGR_IO_NFUNCS,
	        &ioFunctions
	    );

	    // Override read and write handlers
	    ioFunctions.read = io_read_handler;
	    ioFunctions.write = io_write_handler;

	    // Initialize print device
	    iofunc_attr_init(
	        &printDevice.attr,
	        S_IFNAM | 0666,
	        0,
	        0
	    );

	    // Initialize help device (read-only)
	    iofunc_attr_init(
	        &helpDevice.attr,
	        S_IFNAM | 0444,
	        0,
	        0
	    );

	    // Register print manager device
	    printDeviceId = resmgr_attach(
	        dpp,
	        &resmgrAttributes,
	        "/dev/local/printmgr",
	        _FTYPE_ANY,
	        0,
	        &connectFunctions,
	        &ioFunctions,
	        &printDevice.attr
	    );

	    if (printDeviceId == -1)
	    {
	        perror("Unable to register print manager");

	        dispatch_destroy(dpp);

	        return -1;
	    }

	    printf("Registered /dev/local/printmgr\n");

	    // Register help device
	    helpDeviceId = resmgr_attach(
	        dpp,
	        &resmgrAttributes,
	        "/dev/local/printmgr-help",
	        _FTYPE_ANY,
	        0,
	        &connectFunctions,
	        &ioFunctions,
	        &helpDevice.attr
	    );

	    if (helpDeviceId == -1)
	    {
	        perror("Unable to register help device");

	        resmgr_detach(
	            dpp,
	            printDeviceId,
	            _RESMGR_DETACH_PATHNAME
	        );

	        dispatch_destroy(dpp);

	        return -1;
	    }

	    printf("Registered /dev/local/printmgr-help\n");

	    // Allocate dispatch context
	    ctp = dispatch_context_alloc(dpp);

	    if (ctp == NULL)
	    {
	        perror("dispatch_context_alloc");

	        resmgr_detach(dpp, printDeviceId,
	                      _RESMGR_DETACH_PATHNAME);

	        resmgr_detach(dpp, helpDeviceId,
	                      _RESMGR_DETACH_PATHNAME);

	        dispatch_destroy(dpp);

	        return -1;
	    }

	    printf("\nPrint Manager is running!\n");
	    printf("Type commands using the device paths.\n\n");

	    // Main resource manager loop
	    while (!manager->shutdown)
	    {
	        ctp = dispatch_block(ctp);

	        if (ctp == NULL)
	        {
	            perror("dispatch_block");
	            break;
	        }

	        dispatch_handler(ctp);
	    }

	    // Release dispatch context
	    dispatch_context_free(ctp);

	    // Remove registered devices
	    resmgr_detach(
	        dpp,
	        printDeviceId,
	        _RESMGR_DETACH_PATHNAME
	    );

	    resmgr_detach(
	        dpp,
	        helpDeviceId,
	        _RESMGR_DETACH_PATHNAME
	    );

	    // Destroy dispatch structure
	    dispatch_destroy(dpp);

	    printf("Resource Manager stopped.\n");

	    return 0;
	}
