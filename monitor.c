#include "codexion.h"

// check for all coders if their deadline is inferior to now
// set should_stop to 1 and log in case of burnout
// should stop and deadline are protected by state mutex held in sim
// NOTE: return value is not used
static int	check_for_burnout(t_sim *sim, long now)
{
	int	i;

	i = -1;
	while (++i < sim->args.n_coders)
	{
		if (now >= sim->coders[i].deadline)
		{
			sim->should_stop = 1;
			log_event(sim, now, sim->coders[i].id, "burned out");
			return (1);
		}
	}
	return (0);
}

// check if sim should stop and if so 
// wakes up all the coders that are waiting for dongles
void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	long	now;

	sim = (t_sim *)arg;
	while (1)
	{
		// lock the mutex to check if the simulation should stop
		pthread_mutex_lock(&sim->state_mutex);
		if (sim->should_stop)
		{
			pthread_mutex_unlock(&sim->state_mutex);
			return (NULL);
		}
		now = get_timestamp_ms(sim);
		if (check_for_burnout(sim, now))
		{
			pthread_cond_broadcast(&sim->state_cond);
			pthread_mutex_unlock(&sim->state_mutex);
			return (NULL);
		}
		// NOTE: this broadcast do not make sense but if i remove it, it fails first q6 test
		//pthread_cond_broadcast(&sim->state_cond);
		pthread_mutex_unlock(&sim->state_mutex);
		usleep(TICK_US);
	}
	return (NULL);
}
