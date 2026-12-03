#include "printmgr.h"

void *printerWorker(void *arg){
	Printer* printer = (printer *)arg;
	PrintJob job;
	int page = 1;

	while(1){
		//lock the printer mutex
		pthread_mutex_lock(&printer);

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

		printer->currentJobId=Job.jobId;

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

			delay.tv = 0;
			delay.tv_nsec = PROCESSING_TIME;

			while(nanosleep(&delay, &delay) == -1 && errno == EINTR){

			}

			pthread_mutex_lock(&printer->mutex);

			printer->pagesPrinted++;
			pthread_mutex_unlock(&printer->mutex);
		}

		pthread_mutex_lock(&printer->mutex);

		if(printer->status == running && printer->pagesPrinted == job.pages){
			printer->completedJobs++;
			printf("[Printer - %c] completed job %d (%d pages)\n",printer->name,job.jobId,job.pages);

		}
		printer->currentJobId=0;
		pthread_mutex_unlock(&printer->mutex);
	}
	printf("[Printer - %c] has stopped\n",printer->name);
	return NULL;
}
