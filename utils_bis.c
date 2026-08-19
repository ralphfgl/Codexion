/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils_bis.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:02:17 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:02:18 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	*single_coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	sleep_ms(sim, sim->args.time_to_burnout);
	pthread_mutex_lock(&sim->log_mutex);
	printf("%ld %d burned out\n", sim->args.time_to_burnout, coder->id);
	pthread_mutex_unlock(&sim->log_mutex);
	return (NULL);
}

void	sleep_ms(t_sim *sim, long ms)
{
	long	start;

	start = get_timestamp_ms(sim);
	while (get_timestamp_ms(sim) - start < ms)
	{
		if (is_simulation_stopped(sim))
			return ;
		usleep(TICK_US);
	}
}

int	is_simulation_stopped(t_sim *sim)
{
	int	stopped;

	pthread_mutex_lock(&sim->state_mutex);
	stopped = sim->should_stop;
	pthread_mutex_unlock(&sim->state_mutex);
	return (stopped);
}

void	stop_simulation(t_sim *sim)
{
	pthread_mutex_lock(&sim->state_mutex);
	sim->should_stop = 1;
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}

long	ft_strtol_strict(const char *s, int *error)
{
	long	result;
	int		i;

	if (!s || !s[0])
		return (*error = 1, 0);
	result = 0;
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
		{
			*error = 1;
			return (0);
		}
		if (result > (LONG_MAX - (s[i] - '0')) / 10)
		{
			*error = 1;
			return (0);
		}
		result = result * 10 + (s[i] - '0');
		i++;
	}
	*error = 0;
	return (result);
}
