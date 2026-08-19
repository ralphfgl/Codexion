/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 17:06:02 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 18:51:30 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <sys/time.h>
# include <stdlib.h>
# include <stdio.h>
# include <unistd.h>
# include <string.h>
# include <limits.h>

# define TICK_US		500
# define HEAP_CAPACITY	10

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef struct s_args
{
	int			n_coders;
	long		time_to_burnout;
	long		time_to_compile;
	long		time_to_debug;
	long		time_to_refactor;
	long		n_compiles_required;
	long		dongle_cooldown;
	t_scheduler	sched;
}	t_args;

typedef struct s_request
{
	int					coder_id;
	long				deadline;
	int					seq;
	struct s_request	*next;
}	t_request;

typedef struct s_heap
{
	t_request	*data[HEAP_CAPACITY];
	int			size;
	int			capacity;
}	t_heap;

typedef struct s_dongle
{
	int		in_use;
	long	available_at;
	t_heap	sched;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	int				left;
	int				right;
	long			compiles_done;
	long			deadline;
	pthread_t		thread;
	struct s_sim	*sim;
}	t_coder;

typedef struct s_sim
{
	t_args			args;
	t_coder			*coders;
	t_dongle		*dongles;
	struct timeval	start_time;
	pthread_mutex_t	state_mutex;
	pthread_cond_t	state_cond;
	pthread_mutex_t	log_mutex;
	int				should_stop;
	long			seq_counter;
	pthread_t		monitor_thread;
	int				initialized;
	long			comp_nb;
}	t_sim;

// parsing.c
int			parse_args(t_args *args, int ac, char **av);

// init.c
int			init_sim(t_sim *sim, t_args *args);
void		destroy_sim(t_sim *sim);

// heap.c
void		heap_init(t_heap *h);
int			heap_push(t_heap *h, t_request *req, t_scheduler sched);
t_request	*heap_peek(t_heap *h);
void		heap_pop(t_heap *h, t_scheduler sched);
void		heap_rm(t_heap *h, t_request *req, t_scheduler sched);
void		sift_up(t_heap *heap, int index, t_scheduler sched);
void		sift_down(t_heap *heap, int index, t_scheduler sched);

int			is_dongle_ready(t_sim *sim, t_request *req, int dongle_idx);
int			dongle_is_available(t_dongle *d, long now);
int			acquire_dongles(t_coder *coder);
void		release_dongles(t_coder *coder);
void		*coder_routine(void *arg);
void		*single_coder_routine(void *arg);
void		*monitor_routine(void *arg);
void		*ft_calloc(size_t count, size_t size);
long		get_timestamp_ms(t_sim *sim);
void		sleep_ms(t_sim *sim, long ms);
int			is_simulation_stopped(t_sim *sim);
void		stop_simulation(t_sim *sim);
long		ft_strtol_strict(const char *s, int *error);
void		log_event(t_sim *sim, long ts, int coder_id, const char *msg);
void		log_compile(t_sim *sim, long ts, int coder_id, const char *msg);
void		print_usage(void);
void		print_error(const char *msg);

#endif
