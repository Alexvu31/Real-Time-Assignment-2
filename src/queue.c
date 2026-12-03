#include "../include/printmgr.h"

//insert a job into the priority queue.

int enqueueJob(Printer *printer, PrintJob job)
{
	JobNode *newNode = malloc(sizeof(JobNode));

	if (newNode == NULL)
	{
		perror("Unable to allocate job node");
		return -1;
	}

	newNode->job = job;
	newNode ->next = NULL;

	pthread_mutex_lock(&printer->mutex);

	JobNode **current = &printer->queue;

	//Find correct position
	while (*current != NULL && (*current)->job.priority <= job.priority)
			{
		current = &(*current)->next;
			}

	//Insert the new node
	newNode->next = *current;
	*current = newNode;

	printer->queueSize++;

	//Notify the printer worker.
	pthread_cond_signal(&printer->condition);

	pthread_mutex_unlock(&printer->mutex);

	return 0;
}

int dequeueJob(Printer *printer,PrintJob *job)
{
	pthread_mutex_lock(&printer->mutex);

	if (printer->queue == NULL)
		{
		pthread_mutex_unlock(&printer->mutex);
		return -1;
		}

	JobNode *temp = printer->queue;

	*job = temp->job;

	printer->queue = temp->next;

	free(temp);

	printer->queueSize--;

	pthread_mutex_unlock(&printer->mutex);

	return 0;
}

//remove a waiting job
int removeJob(Printer *printer, int jobId)
{
	pthread_mutex_lock(&printer->mutex);

	JobNode **current = &printer->queue;

	while (*current != NULL)
	{
		if((*current)->job.jobId == jobId)
		{
			JobNode *temp = *current;

			*current = temp->next;

			free(temp);

			printer->queueSize--;

			pthread_mutex_unlock(&printer->mutex);

			return 0;
		}

		current = &(*current)->next;
	}

	pthread_mutex_unlock(&printer->mutex);

	return -1;
}

// Check whether a job exists in the waiting queue.
int findJob(Printer *printer, int jobId)
{
    pthread_mutex_lock(&printer->mutex);

    JobNode *current = printer->queue;

    while (current != NULL)
    {
        if (current->job.jobId == jobId)
        {
            pthread_mutex_unlock(&printer->mutex);
            return 1;
        }

        current = current->next;
    }

    pthread_mutex_unlock(&printer->mutex);

    return 0;
}
