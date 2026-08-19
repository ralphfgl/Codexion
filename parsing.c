/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:01:36 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:01:38 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	parse_field(const char *str, long *output, long min_value)
{
	int	error;

	*output = ft_strtol_strict(str, &error);
	if (error || *output < min_value)
		return (1);
	return (0);
}

// convert sched string to enum value
static int	parse_scheduler(t_args *args, const char *str)
{
	if (!strcmp(str, "fifo"))
		args->sched = FIFO;
	else if (!strcmp(str, "edf"))
		args->sched = EDF;
	else
	{
		print_error("scheduler must be 'fifo' or 'edf'");
		return (1);
	}
	return (0);
}

int	parse_args(t_args *args, int ac, char **av)
{
	long	n_coders;

	(void)ac;
	if (parse_field(av[1], &n_coders, 1))
		return (print_error("invalid number_of_coders (must be >= 1)"), 1);
	if (n_coders > INT_MAX)
		return (print_error("number_of_coders too large"), 1);
	args->n_coders = (int)n_coders;
	if (parse_field(av[2], &args->time_to_burnout, 0))
		return (print_error("invalid time_to_burnout"), 1);
	if (parse_field(av[3], &args->time_to_compile, 0))
		return (print_error("invalid time_to_compile"), 1);
	if (parse_field(av[4], &args->time_to_debug, 0))
		return (print_error("invalid time_to_debug"), 1);
	if (parse_field(av[5], &args->time_to_refactor, 0))
		return (print_error("invalid time_to_refactor"), 1);
	if (parse_field(av[6], &args->n_compiles_required, 0))
		return (print_error("invalid number_of_compiles_required"), 1);
	if (parse_field(av[7], &args->dongle_cooldown, 0))
		return (print_error("invalid dongle_cooldown"), 1);
	return (parse_scheduler(args, av[8]));
}
