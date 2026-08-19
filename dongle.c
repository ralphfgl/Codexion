#include "codexion.h"
#include <bits/time.h>
#include <pthread.h>
#include <time.h>

// check if dongle not in use
// check if dongle not in cooldown
// check if request at top of the heap
static int	is_dongle_ready(t_sim *sim, t_request *req, int dongle_idx)
{
	long		now;
	t_dongle	*dongle;

	now = get_timestamp_ms(sim);
	dongle = &sim->dongles[dongle_idx];
	return (!dongle->in_use && now >= dongle->available_at
		&& heap_peek(&dongle->scheduler) == req);
}

// NOTE: new version of both ready that check if dongle are used
static int	both_ready(t_coder *coder, t_request *req)
{
	t_sim		*sim;
	long		now;
	t_dongle	*left;
	t_dongle	*right;

	sim = coder->sim;
	now = get_timestamp_ms(sim);
	left = &sim->dongles[coder->left];
	right = &sim->dongles[coder->right];
	return (!left->in_use && now >= left->available_at &&
		 !right->in_use && now >= right->available_at);
}

// old version of both ready with heap
// static int	both_ready(t_coder *coder, t_request *req)
// {
// 	t_sim	*sim;
//
// 	sim = coder->sim;
// 	if (!is_dongle_ready(sim, req, coder->left))
// 		return (0);
// 	if (!is_dongle_ready(sim, req, coder->right))
// 		return (0);
// 	return (1);
// }

// request is on the stack, it is created in acquire_dongle
// the same pointer is passed to both heap dongle.
// the request is cleaned when acquire_dongle exit after waiting for dongle
static int	submit_request(t_coder *coder, t_request *req)
{
	t_sim	*sim;
	long	now;

	sim = coder->sim;
	// the mutex protect should stop and coder deadline
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->should_stop)
		return (pthread_mutex_unlock(&sim->state_mutex), 0);
	now = get_timestamp_ms(sim);
	req->coder_id = coder->id;
	req->seq = sim->seq_counter++;
	req->deadline = coder->deadline;
	// if the push on the second heap fail, we remove from the first heap
	// heap push return -1 if capacity is not big enough
	if (heap_push(&sim->dongles[coder->left].scheduler, req, sim->args.sched) == -1)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	if (heap_push(&sim->dongles[coder->right].scheduler, req, sim->args.sched) == -1)
	{
		heap_remove(&sim->dongles[coder->left].scheduler, req, sim->args.sched);
		// this broadcast is used to wake up the thread if a coder remove its request
		// NOTE: note sure its mandatory
		pthread_cond_broadcast(&sim->state_cond);
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

// grant dongle is protected by state mutex
// both dongle heap are pop because we should be garantee at this moment that the coder request are at the top of both heap (both ready is true)
// OLD VERSION of grant_dongles
// static void	grant_dongles(t_coder *coder)
// {
// 	t_sim	*sim;
// 	long	timestamp;
//
// 	sim = coder->sim;
// 	timestamp = get_timestamp_ms(sim);
// 	heap_pop(&sim->dongles[coder->left].scheduler, sim->args.sched);
// 	sim->dongles[coder->left].in_use = 1;
// 	heap_pop(&sim->dongles[coder->right].scheduler, sim->args.sched);
// 	sim->dongles[coder->right].in_use = 1;
// 	log_event(sim, timestamp, coder->id, "has taken a dongle");
// 	log_event(sim, timestamp, coder->id, "has taken a dongle");
// }

static void grant_dongles(t_coder *coder)
{
    t_sim *sim = coder->sim;
    long timestamp = get_timestamp_ms(sim);
    
    // Find and remove this coder's request from both heaps
    // Since we know both dongles are free, we can just pop the top
    // if it's this coder, or find it if it's not at top
    t_heap *left_heap = &sim->dongles[coder->left].scheduler;
    t_heap *right_heap = &sim->dongles[coder->right].scheduler;
    
    // Remove from left
    for (int i = 0; i < left_heap->size; i++)
    {
        if (left_heap->data[i]->coder_id == coder->id)
        {
            heap_remove(left_heap, left_heap->data[i], sim->args.sched);
            break;
        }
    }
    
    // Remove from right
    for (int i = 0; i < right_heap->size; i++)
    {
        if (right_heap->data[i]->coder_id == coder->id)
        {
            heap_remove(right_heap, right_heap->data[i], sim->args.sched);
            break;
        }
    }
    
    sim->dongles[coder->left].in_use = 1;
    sim->dongles[coder->right].in_use = 1;
    
    log_event(sim, timestamp, coder->id, "has taken a dongle");
    log_event(sim, timestamp, coder->id, "has taken a dongle");
}



// lock the state_mutex (same use by monitor to see if should stop and deadline)

static int	wait_for_dongles(t_coder *coder, t_request *req)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	// while the dongles arent ready, wait
	while (!both_ready(coder, req))
	{
		// if sim should stop : wakes other thread and remove request from heap
		if (sim->should_stop)
		{
			heap_remove(&sim->dongles[coder->left].scheduler, req, sim->args.sched);
			heap_remove(&sim->dongles[coder->right].scheduler, req, sim->args.sched);
			pthread_cond_broadcast(&sim->state_cond);
			pthread_mutex_unlock(&sim->state_mutex);
			return (0);
		}
		// NOTE: i try to use a timedwait so that if the coder that release the dongle is doing so while the thread is not waiting, this cond wait is not blocking
		//
		//pthread_cond_wait(&sim->state_cond, &sim->state_mutex);
		//
		// trying timedwait instead (wait a finite amout of time)
		struct timespec timeout;
		clock_gettime(CLOCK_REALTIME, &timeout);
		timeout.tv_nsec += 500;
		pthread_cond_timedwait(&sim->state_cond, &sim->state_mutex, &timeout);
	}
	grant_dongles(coder);
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}


// wait for dongles -> return 1 when both dongles are taken (dongle in use, logging is done)
// -> return 0 if sim should stop
// submit request -> return 0 if sim should stop OR if heap is full and request cannot be pushed
//

int	acquire_dongles(t_coder *coder)
{
	t_request	request;

	if (!submit_request(coder, &request))
		return (0);
	return (wait_for_dongles(coder, &request));
}

void	release_dongles(t_coder *coder)
{
	t_sim	*sim;
	long	t;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	t = get_timestamp_ms(sim);
	sim->dongles[coder->left].in_use = 0;
	sim->dongles[coder->left].available_at = t + sim->args.dongle_cooldown;
	sim->dongles[coder->right].in_use = 0;
	sim->dongles[coder->right].available_at = t + sim->args.dongle_cooldown;
	// broadcast on release
	// NOTE: THIS SHOULD WAKE THE WAITING THREAD
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}
