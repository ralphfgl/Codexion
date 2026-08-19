/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:04:43 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:04:44 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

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

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	long	now;

	sim = (t_sim *)arg;
	while (1)
	{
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
		pthread_cond_broadcast(&sim->state_cond);
		pthread_mutex_unlock(&sim->state_mutex);
		usleep(TICK_US);
	}
	return (NULL);
}
