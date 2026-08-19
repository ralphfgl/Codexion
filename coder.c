/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 16:12:30 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 21:22:12 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>

static void	start_compiling(t_coder *coder)
{
	t_sim	*sim;
	long	timestamp;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	timestamp = get_timestamp_ms(sim);
	coder->deadline = timestamp + sim->args.time_to_burnout;
	sim->comp_nb = coder->compiles_done + 1;
	pthread_mutex_unlock(&sim->state_mutex);
	log_compile(sim, timestamp, coder->id, "is compiling");
}

static int	all_compiles_done(t_sim *sim)
{
	int	i;

	i = -1;
	while (++i < sim->args.n_coders)
		if (sim->coders[i].compiles_done < sim->args.n_compiles_required)
			return (0);
	return (1);
}

static void	record_compile_progress(t_sim *sim, t_coder *coder)
{
	pthread_mutex_lock(&sim->state_mutex);
	coder->compiles_done++;
	if (all_compiles_done(sim))
		sim->should_stop = 1;
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}

static int	debug_and_refactor(t_coder *coder)
{
	t_sim	*sim;
	long	timestamp;

	sim = coder->sim;
	timestamp = get_timestamp_ms(sim);
	log_event(sim, timestamp, coder->id, "is debugging");
	sleep_ms(sim, sim->args.time_to_debug);
	if (is_simulation_stopped(sim))
		return (0);
	timestamp = get_timestamp_ms(sim);
	log_event(sim, timestamp, coder->id, "is refactoring");
	sleep_ms(sim, sim->args.time_to_refactor);
	return (1);
}

static void	wait_for_start(t_coder *coder)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->start_mutex);
	if (coder->id % 2 == 0)
	{
		while (!sim->started_odd)
			pthread_cond_wait(&sim->start_cond, &sim->start_mutex);
	}
	pthread_mutex_unlock(&sim->start_mutex);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	while (!is_simulation_stopped(sim))
	{
		if (!acquire_dongles(coder))
			break ;
		start_compiling(coder);
		sleep_ms(sim, sim->args.time_to_compile);
		release_dongles(coder);
		if (is_simulation_stopped(sim))
			break ;
		record_compile_progress(sim, coder);
		if (is_simulation_stopped(sim))
			break ;
		if (!debug_and_refactor(coder))
			break ;
	}
	return (NULL);
}
