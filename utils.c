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

// getter for should stop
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
