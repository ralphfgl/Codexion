/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_bis.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 18:46:35 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 18:51:18 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	is_dongle_ready(t_sim *sim, t_request *req, int dongle_idx)
{
	long		now;
	t_dongle	*dongle;

	now = get_timestamp_ms(sim);
	dongle = &sim->dongles[dongle_idx];
	return (!dongle->in_use && now >= dongle->available_at
		&& heap_peek(&dongle->sched) == req);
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
	pthread_cond_broadcast(&sim->state_cond);
	pthread_mutex_unlock(&sim->state_mutex);
}
