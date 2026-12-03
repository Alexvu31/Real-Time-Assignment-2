#define true  1
#define false 0
#include "../include/printmgr.h"

void *printerWorker(void *arg){
	Printer *printer = (Printer *)arg;
	    PrintJob job;

	    printf("[Printer-%c] Worker started.\n", printer->name);

	    while (1)
	    {
	        pthread_mutex_lock(&printer->mutex);

	        // Wait until a job is available or printer is resumed
	        while (printer->status == Paused ||
	               (printer->queue == NULL &&
	                printer->status != Shutdown))
	        {
	            pthread_cond_wait(&printer->condition,
	                              &printer->mutex);
	        }

	        // Check shutdown
	        if (printer->status == Shutdown)
	        {
	            pthread_mutex_unlock(&printer->mutex);
	            break;
	        }

	        // Remove job from queue
	        JobNode *temp = printer->queue;
	        printer->queue = temp->next;

	        // IMPORTANT: Copy job before freeing node
	        job = temp->job;

	        free(temp);

	        printer->queueSize--;
	        printer->currentJobId = job.jobId;
	        printer->pagesPrinted = 0;

	        pthread_mutex_unlock(&printer->mutex);

	        // Process each page
	        for (int page = 1; page <= job.pages; page++)
	        {
	            pthread_mutex_lock(&printer->mutex);

	            while (printer->status == Paused)
	            {
	                pthread_cond_wait(&printer->condition,
	                                  &printer->mutex);
	            }

	            if (printer->status == Shutdown)
	            {
	                pthread_mutex_unlock(&printer->mutex);
	                break;
	            }

	            pthread_mutex_unlock(&printer->mutex);

	            // Simulate printing one page
	            struct timespec delay;
	            delay.tv_sec = 0;
	            delay.tv_nsec = PROCESSING_TIME;

	            while (nanosleep(&delay, &delay) == -1 &&
	                   errno == EINTR)
	            {
	            }

	            pthread_mutex_lock(&printer->mutex);

	            printer->pagesPrinted++;

	            pthread_mutex_unlock(&printer->mutex);
	        }

	        pthread_mutex_lock(&printer->mutex);

	        // Only count successfully completed jobs
	        if (printer->status == Running &&
	            printer->pagesPrinted == job.pages)
	        {
	            printer->completedJobs++;

	            printf("[Printer-%c] Completed Job %d (%d pages)\n",
	                   printer->name,
	                   job.jobId,
	                   job.pages);
	        }

	        printer->currentJobId = 0;
	        printer->pagesPrinted = 0;

	        pthread_mutex_unlock(&printer->mutex);
	    }

	    printf("[Printer-%c] Worker has stopped.\n",
	           printer->name);

	    return NULL;
}

//pauses the printer given
void pausePrinter(Printer *printer){
	pthread_mutex_lock(&printer->mutex);
	//check if the printer is shutting down
	if(printer->status==Shutdown){
		printf("[Printer - %c] Can't be paused due to shutting down\n",printer->name);
		return;
	}
	//check if the printer is already paused
	if(printer->status==Paused){
		printf("[Printer - %c] Already paused\n",printer->name);
		return;
	}
	//pause the printer
	printer->status=Paused;
	 pthread_mutex_unlock(&printer->mutex);
	return;
}

//resumes the printer given
void resumePrinter(Printer *printer){
	  pthread_mutex_lock(&printer->mutex);
	//check if the printer is shutting down
	if(printer->status==Shutdown){
		printf("[Printer - %c] Can't be resumed due to shutting down\n",printer->name);
		return;
	}
	//check if the printer is already Running
	if(printer->status==Running){
		printf("[Printer - %c] Already Running\n",printer->name);
		return;
	}
	//Resume the printer

	printer->status=Running;
	pthread_cond_broadcast(&printer->condition);

	 pthread_mutex_unlock(&printer->mutex);
	return;
}

//cancel a job
int cancelJob(PrintManager *manager, int jobId){
	int jobFound = false;
	char printerName = ' ' ;
	Printer* printerA = &manager->printerA;
	Printer* printerB = &manager->printerB;
	if(printerA->currentJobId == jobId || printerB->currentJobId == jobId){
		printf("Unable to cancel print as it is running");
		return 1;
	}
	//see if the job is in the queue of printer A
	if(findJob(printerA, jobId)){
		jobFound= true;
		printerName = 'A';
	}//see if the job is in the queue of printer B
	if(findJob(printerB, jobId)){
		jobFound= true;
		printerName = 'B';
	}
	if(jobFound == 0){
		printf("%d does not exist",jobId);
		return 1;
	}

	//remove the job from the correct printer
	if(printerName == 'A'){
		removeJob(printerA,jobId);
	}else if(printerName =='B'){
		removeJob(printerB, jobId);
	}
	return 0;
}

//Create a job
int submitJob(PrintManager *manager, char printer,int pages, int priority){
	 // Validate printer
	    if (printer != 'A' && printer != 'B')
	    {
	        printf("Invalid printer. Choose A or B.\n");
	        return -1;
	    }

	    // Validate pages
	    if (pages < 1 || pages > 100)
	    {
	        printf("Pages must be between 1 and 100.\n");
	        return -1;
	    }

	    // Validate priority
	    if (priority < 1 || priority > 5)
	    {
	        printf("Priority must be between 1 and 5.\n");
	        return -1;
	    }

	    PrintJob job;

	    // Generate unique job ID
	    pthread_mutex_lock(&manager->jobIdMutex);

	    job.jobId = manager->nextJobId++;

	    pthread_mutex_unlock(&manager->jobIdMutex);

	    // Populate job information
	    job.pages = pages;
	    job.printer = printer;
	    job.priority = priority;
	    job.submissionTime = time(NULL);

	    // Select printer
	    Printer *target;

	    if (printer == 'A')
	    {
	        target = &manager->printerA;
	    }
	    else
	    {
	        target = &manager->printerB;
	    }

	    // Add job to queue
	    if (enqueueJob(target, job) != 0)
	    {
	        printf("Failed to submit job.\n");
	        return -1;
	    }

	    printf("Job %d queued for Printer-%c\n",
	           job.jobId, printer);

	    return job.jobId;
}


