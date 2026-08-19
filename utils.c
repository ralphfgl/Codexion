/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:01:55 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:02:21 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <pthread.h>
#include <sys/time.h>
#include <unistd.h>

void	*ft_calloc(size_t count, size_t size)
{
	void	*ptr;
	size_t	total_size;

	if (count == 0 || size == 0)
		return (NULL);
	total_size = count * size;
	if (total_size / size != count)
		return (NULL);
	ptr = malloc(total_size);
	if (!ptr)
		return (NULL);
	memset(ptr, 0, total_size);
	return (ptr);
}

long	get_timestamp_ms(t_sim *sim)
{
	struct timeval	tv;
	long			sec_diff;
	long			usec_diff;

	gettimeofday(&tv, NULL);
	sec_diff = tv.tv_sec - sim->start_time.tv_sec;
	usec_diff = tv.tv_usec - sim->start_time.tv_usec;
	return (sec_diff * 1000 + usec_diff / 1000);
}
