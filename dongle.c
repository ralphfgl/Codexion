/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:09:14 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 19:51:39 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <bits/time.h>
#include <pthread.h>
#include <time.h>

// static int	both_ready(t_coder *coder, t_request *req)
// {
// 	t_sim		*sim;
// 	long		now;
// 	t_dongle	*left;
// 	t_dongle	*right;
//
// 	sim = coder->sim;
// 	now = get_timestamp_ms(sim);
// 	left = &sim->dongles[coder->left];
// 	right = &sim->dongles[coder->right];
// 	return (!left->in_use && now >= left->available_at
// 		&& !right->in_use && now >= right->available_at);
// }

static int both_ready(t_coder *coder, t_request *req)
{
    t_sim       *sim;
    long        now;
    t_dongle    *left;
    t_dongle    *right;
    t_coder     *neighbor_left;
    t_coder     *neighbor_right;

    sim = coder->sim;
    now = get_timestamp_ms(sim);
    left = &sim->dongles[coder->left];
    right = &sim->dongles[coder->right];

    // Both dongles must be physically available
    if (left->in_use || now < left->available_at || 
        right->in_use || now < right->available_at)
        return (0);

    // For EDF: check neighbors' deadlines
    if (sim->args.sched == EDF)
    {
        neighbor_left = &sim->coders[coder->left];
        neighbor_right = &sim->coders[coder->right];
    }

    return (1);
}

// static int	both_ready(t_coder *coder, t_request *req)
// {
// 	t_sim	*sim;
//
// 	sim = coder->sim;
// 	return (is_dongle_ready(sim, req, coder->left)
// 		&& is_dongle_ready(sim, req, coder->right));
// }

static int	submit_request(t_coder *coder, t_request *req)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->should_stop)
		return (pthread_mutex_unlock(&sim->state_mutex), 0);
	req->coder_id = coder->id;
	req->seq = sim->seq_counter++;
	req->deadline = coder->deadline;
	if (heap_push(&sim->dongles[coder->left].sched,
			req, sim->args.sched) == -1)
		return (pthread_mutex_unlock(&sim->state_mutex), 0);
	if (heap_push(&sim->dongles[coder->right].sched,
			req, sim->args.sched) == -1)
	{
		heap_rm(&sim->dongles[coder->left].sched, req, sim->args.sched);
		pthread_cond_broadcast(&sim->state_cond);
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

static void	grant_dongles(t_coder *coder)
{
	t_sim	*sim;
	long	timestamp;
	t_heap	*left_heap;
	t_heap	*right_heap;
	int		i;

	sim = coder->sim;
	timestamp = get_timestamp_ms(sim);
	left_heap = &sim->dongles[coder->left].sched;
	right_heap = &sim->dongles[coder->right].sched;
	i = -1;
	while (++i < left_heap->size)
		if (left_heap->data[i]->coder_id == coder->id)
		{
			heap_rm(left_heap, left_heap->data[i], sim->args.sched);
			break;
		}
	i = -1;
	while (++i < right_heap->size)
		if (right_heap->data[i]->coder_id == coder->id)
		{
			heap_rm(right_heap, right_heap->data[i], sim->args.sched);
			break;
		}
	sim->dongles[coder->left].in_use = 1;
	sim->dongles[coder->right].in_use = 1;
	log_event(sim, timestamp, coder->id, "has taken a dongle");
	log_event(sim, timestamp, coder->id, "has taken a dongle");
}

static int	wait_for_dongles(t_coder *coder, t_request *req)
{
	t_sim			*sim;
	struct timespec	timeout;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	while (!both_ready(coder, req))
	{
		if (sim->should_stop)
		{
			heap_rm(&sim->dongles[coder->left].sched, req, sim->args.sched);
			heap_rm(&sim->dongles[coder->right].sched, req, sim->args.sched);
			pthread_cond_broadcast(&sim->state_cond);
			pthread_mutex_unlock(&sim->state_mutex);
			return (0);
		}
		clock_gettime(CLOCK_REALTIME, &timeout);
		timeout.tv_nsec += 500;
		pthread_cond_timedwait(&sim->state_cond, &sim->state_mutex, &timeout);
	}
	grant_dongles(coder);
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

int	acquire_dongles(t_coder *coder)
{
	t_request	request;

	if (!submit_request(coder, &request))
		return (0);
	return (wait_for_dongles(coder, &request));
}
