#include "codexion.h"
#include <pthread.h>

static int	is_dongle_ready(t_sim *sim, t_request *req, int dongle_idx)
{
	long		now;
	t_dongle	*dongle;

	now = get_timestamp_ms(sim);
	dongle = &sim->dongles[dongle_idx];
	return (!dongle->in_use && now >= dongle->available_at
		&& heap_peek(&dongle->scheduler) == req);
}

static int	both_ready(t_coder *coder, t_request *req, int single)
{
	t_sim	*sim;

	sim = coder->sim;
	if (!is_dongle_ready(sim, req, coder->left))
		return (0);
	if (!single && !is_dongle_ready(sim, req, coder->right))
		return (0);
	return (1);
}

static int	submit_request(t_coder *coder, t_request *req, int single)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	if (sim->should_stop)
		return (pthread_mutex_unlock(&sim->state_mutex), 0);
	req->coder_id = coder->id;
	req->seq = sim->seq_counter++;
	req->deadline = coder->deadline;
	if (heap_push(&sim->dongles[coder->left].scheduler, req, sim->args.sched) == -1)
	{
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	if (!single && heap_push(&sim->dongles[coder->right].scheduler,
			req, sim->args.sched) == -1)
	{
		heap_remove(&sim->dongles[coder->left].scheduler, req, sim->args.sched);
		pthread_cond_broadcast(&sim->state_cond);
		pthread_mutex_unlock(&sim->state_mutex);
		return (0);
	}
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}
// static int	submit_request(t_coder *coder, t_request *req, int single)
// {
// 	t_sim	*sim;
//
// 	sim = coder->sim;
// 	pthread_mutex_lock(&sim->state_mutex);
// 	if (sim->should_stop)
// 		return (pthread_mutex_unlock(&sim->state_mutex), 0);
// 	req->coder_id = coder->id;
// 	req->seq = sim->seq_counter++;
// 	req->deadline = coder->deadline;
// 	if (heap_push(&sim->dongles[coder->left].scheduler, req, sim->args.sched) == -1)
// 	{
// 		pthread_mutex_unlock(&sim->state_mutex);
// 		return (0);
// 	}
// 	if (coder->right != coder->left && heap_push(&sim->dongles[coder->right].scheduler,
// 			req, sim->args.sched) == -1)
// 	{
// 		pthread_mutex_unlock(&sim->state_mutex);
// 		heap_remove(&sim->dongles[coder->right].scheduler, req, sim->args.sched);
// 		return (0);
// 	}
// 	pthread_mutex_unlock(&sim->state_mutex);
// 	return (1);
// }

static void	grant_dongles(t_coder *coder, int single)
{
	t_sim	*sim;
	long	timestamp;

	sim = coder->sim;
	heap_pop(&sim->dongles[coder->left].scheduler, sim->args.sched);
	sim->dongles[coder->left].in_use = 1;
	timestamp = get_timestamp_ms(sim);
	log_event(sim, timestamp, coder->id, "has taken a dongle");
	if (!single)
	{
		heap_pop(&sim->dongles[coder->right].scheduler, sim->args.sched);
		sim->dongles[coder->right].in_use = 1;
		timestamp = get_timestamp_ms(sim);
		log_event(sim, timestamp, coder->id, "has taken a dongle");
	}
}

static int	wait_for_dongles(t_coder *coder, t_request *req, int single)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	while (!both_ready(coder, req, single))
	{
		if (sim->should_stop)
		{
			heap_remove(&sim->dongles[coder->left].scheduler, req, sim->args.sched);
			if (!single)
				heap_remove(&sim->dongles[coder->right].scheduler, req, sim->args.sched);
			pthread_mutex_unlock(&sim->state_mutex);
			return (0);
		}
		pthread_cond_wait(&sim->state_cond, &sim->state_mutex);
	}
	grant_dongles(coder, single);
	pthread_mutex_unlock(&sim->state_mutex);
	return (1);
}

int	acquire_dongles(t_coder *coder)
{
	t_request	request;
	int			single_dongle;

	single_dongle = (coder->left == coder -> right);
	if (!submit_request(coder, &request, single_dongle))
		return (0);
	return (wait_for_dongles(coder, &request, single_dongle));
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
	if (coder->left != coder->right)
	{
		sim->dongles[coder->right].in_use = 0;
		sim->dongles[coder->right].available_at = t + sim->args.dongle_cooldown;
	}
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}
