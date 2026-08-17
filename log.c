#include "codexion.h"

void	log_compile(t_sim *sim, long timestamp, int coder_id, const char *msg, long compile_number)
{
	if (!sim || !msg)
		return ;
	pthread_mutex_lock(&sim->log_mutex);
	printf("%ld %d %s (%ld)\n", timestamp, coder_id, msg, sim->coders[coder_id].compiles_done + 1);
	fflush(stdout);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	log_event(t_sim *sim, long timestamp, int coder_id, const char *msg)
{
	if (!sim || !msg)
		return ;
	pthread_mutex_lock(&sim->log_mutex);
	printf("%ld %d %s\n", timestamp, coder_id, msg);
	fflush(stdout);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	print_usage(void)
{
	fprintf(stderr, "Usage: ./codexion number_of_coders time_to_burnout");
	fprintf(stderr, " time_to_compile time_to_debug time_to_refactor");
	fprintf(stderr, " number_of_compiles_required dongle_cooldown");
	fprintf(stderr, " scheduler(fifo|edf)\n");
}

void	print_error(const char *msg)
{
	if (msg)
		fprintf(stderr, "codexion: error %s\n", msg);
}
