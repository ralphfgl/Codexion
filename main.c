/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/17 16:30:54 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 21:42:14 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	create_coder_threads(t_sim *sim, int start)
{
	int	i;

	i = start;
	while (i < sim->args.n_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL,
				&coder_routine, &sim->coders[i]))
		{
			stop_simulation(sim);
			return (1);
		}
		i += 2;
	}
	return (0);
}

static int	start_simulation_threads(t_sim *sim)
{
	if (sim->args.n_coders == 1)
	{
		if (pthread_create(&sim->coders[0].thread, NULL,
				&single_coder_routine, &sim->coders[0]))
			return (1);
		return (0);
	}
	if (pthread_create(&sim->monitor_thread, NULL, &monitor_routine, sim))
		return (1);
	if (create_coder_threads(sim, 0))
		return (1);
	usleep(1000);
	if (create_coder_threads(sim, 1))
		return (1);
	return (0);
}

static void	wait_for_simulation_end(t_sim *sim)
{
	int	i;

	i = -1;
	while (++i < sim->args.n_coders)
		pthread_join(sim->coders[i].thread, NULL);
	stop_simulation(sim);
	if (sim->args.n_coders != 1)
		pthread_join(sim->monitor_thread, NULL);
}

// launch the simulation
int	main(int ac, char **av)
{
	t_args		args;
	t_sim		sim;

	if (ac != 9)
		return (print_usage(), 1);
	if (parse_args(&args, ac, av))
		return (1);
	if (init_sim(&sim, &args))
		return (print_error("Failed to initialize simulation"), 1);
	if (start_simulation_threads(&sim))
	{
		destroy_sim(&sim);
		return (print_error("Failed to create threads"), 1);
	}
	wait_for_simulation_end(&sim);
	destroy_sim(&sim);
	return (0);
}
