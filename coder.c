#include "codexion.h"
#include <pthread.h>

// according to subject, the burnout timer start at the beg fo the compiling
static void	start_compiling(t_coder *coder)
{
	t_sim	*sim;
	long	timestamp;
	long	compile_number;

	sim = coder->sim;
	pthread_mutex_lock(&sim->state_mutex);
	timestamp = get_timestamp_ms(sim);
	coder->deadline = timestamp + sim->args.time_to_burnout;
	compile_number = coder->compiles_done + 1;
	pthread_mutex_unlock(&sim->state_mutex);
	log_compile(sim, timestamp, coder->id, "is compiling", compile_number);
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

// for debugging
// static int	all_compiles_done(t_sim *sim)
// {
// 	int	i;
//
// 	i = -1;
// 	while (++i < sim->args.n_coders)
// 	{
// 		printf("coder %d: %ld/%ld\n",
// 			sim->coders[i].id,
// 			sim->coders[i].compiles_done,
// 			sim->args.n_compiles_required);
//
// 		if (sim->coders[i].compiles_done
// 			< sim->args.n_compiles_required)
// 			return (0);
// 	}
// 	return (1);
// }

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


// is_simulation_stopped -> getter for should stop, if should_stop is 1, the while loop will quit
// acquire_dongles
void	*coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	while (!is_simulation_stopped(sim))
	{
		// acquire dongle return 0 if sim should stop
		// return 1 if dongle are taken
		if (!acquire_dongles(coder))
			break ;
		// log and reset the deadline of the coder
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

// coder routine when only one coder
// it is hardcodded
void	*single_coder_routine(void *arg)
{
	t_coder	*coder;
	t_sim	*sim;

	coder = (t_coder *)arg;
	sim = coder->sim;
	sleep_ms(sim, sim->args.time_to_burnout);
	printf("%ld %d burned out\n", sim->args.time_to_burnout, coder->id);
	return (NULL);
}
