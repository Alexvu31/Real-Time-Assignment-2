#define true  1
#define false 0
#include "../include/printmgr.h"

void *printerWorker(void *arg){
	Printer* printer = (Printer *)arg;
	PrintJob job;
	int page = 1;

	while(1){
		//lock the printer mutex
		pthread_mutex_lock(&printer->mutex);

		while(printer->status == Paused || printer->queue == NULL){
			pthread_cond_wait(&printer->condition, &printer->mutex);
		}

		if(printer->status==Shutdown){
			pthread_mutex_unlock(&printer->mutex);
			break;
		}

		JobNode *temp = printer->queue;

		printer->queue = temp->next;

		free(temp);

		printer->queueSize--;

		printer->currentJobId= job.jobId;

		pthread_mutex_unlock(&printer->mutex);

		for(page =1; page <= job.pages; page++){
			pthread_mutex_lock(&printer->mutex);
			if(printer->status == Paused){
				pthread_cond_wait(&printer->condition, &printer->mutex);
			}
			if(printer->status==Shutdown){
				pthread_mutex_unlock(&printer->mutex);
				break;
			}
			pthread_mutex_unlock(&printer->mutex);

			struct timespec delay;

			delay.tv_sec = 0;
			delay.tv_nsec = PROCESSING_TIME;

			while(nanosleep(&delay, &delay) == -1 && errno == EINTR){

			}

			pthread_mutex_lock(&printer->mutex);

			printer->pagesPrinted++;
			pthread_mutex_unlock(&printer->mutex);
		}

		pthread_mutex_lock(&printer->mutex);

		if(printer->status == Running && printer->pagesPrinted == job.pages){
			printer->completedJobs++;
			printf("[Printer - %c] completed job %d (%d pages)\n",printer->name,job.jobId,job.pages);

		}
		printer->currentJobId=0;
		pthread_mutex_unlock(&printer->mutex);
	}
	printf("[Printer - %c] has stopped\n",printer->name);
	return NULL;
}

//pauses the printer given
void pausePrinter(Printer *printer){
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
	return;
}

//resumes the printer given
void resumePrinter(Printer *printer){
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
	PrintJob job;
	Printer* printerA = &manager->printerA;
	Printer* printerB = &manager->printerB;

	job.jobId = manager->nextJobId +1;
	job.pages = pages;
	job.printer = printer;
	job.priority = priority;

	if(printer == 'A'){
		enqueueJob(printerA,job);
		printf("Job %d queued for printed-%c\n",job.jobId,printer);
	}else if (printer == 'B'){
		enqueueJob(printerB,job);
		printf("Job %d queued for printed-%c\n",job.jobId,printer);
	}
	return 0;
}


