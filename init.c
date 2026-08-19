/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:02:40 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:15:17 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <limits.h>
#include <pthread.h>
#include <sys/time.h>

static int	allocate_ressources(t_sim *sim)
{
	sim->coders = ft_calloc(sim->args.n_coders, sizeof(t_coder));
	sim->dongles = ft_calloc(sim->args.n_coders, sizeof(t_dongle));
	return (sim->coders != NULL && sim->dongles != NULL);
}

static void	init_dongle(t_dongle *dongle)
{
	dongle->in_use = 0;
	dongle->available_at = 0;
	heap_init(&dongle->sched);
}

static void	init_coder(t_coder *coder, int id, int n_coders, t_sim *sim)
{
	coder->id = id;
	coder->left = id - 1;
	coder->right = id % n_coders;
	coder->compiles_done = 0;
	coder->deadline = sim->args.time_to_burnout;
	coder->sim = sim;
}

int	init_sim(t_sim *sim, t_args *args)
{
	int	i;

	memset(sim, 0, sizeof(t_sim));
	sim->args = *args;
	if (!allocate_ressources(sim))
		return (destroy_sim(sim), 1);
	i = -1;
	while (++i < sim->args.n_coders)
		init_dongle(&sim->dongles[i]);
	i = -1;
	while (++i < sim->args.n_coders)
		init_coder(&sim->coders[i], i + 1, sim->args.n_coders, sim);
	gettimeofday(&sim->start_time, NULL);
	pthread_mutex_init(&sim->state_mutex, NULL);
	pthread_cond_init(&sim->state_cond, NULL);
	pthread_mutex_init(&sim->log_mutex, NULL);
	sim->initialized = 1;
	return (0);
}

void	destroy_sim(t_sim *sim)
{
	int	i;

	if (!sim->initialized)
		return ;
	if (sim->dongles)
	{
		free(sim->dongles);
		sim->dongles = NULL;
	}
	free(sim->coders);
	sim->coders = NULL;
	pthread_mutex_destroy(&sim->state_mutex);
	pthread_cond_destroy(&sim->state_cond);
	pthread_mutex_destroy(&sim->log_mutex);
	sim->initialized = 0;
}
