/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: topnomen <topnomen@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:09:40 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/16 01:58:18 by topnomen         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <unistd.h>
# include <limits.h>
# include <sys/time.h>

typedef enum e_scheduler
{
	FIFO,
	EDF
}	t_scheduler;

typedef struct s_config
{
	int			number_of_coders;
	int			time_to_burnout;
	int			time_to_compile;
	int			time_to_debug;
	int			time_to_refactor;
	int			number_of_compiles_required;
	int			dongle_cooldown;
	t_scheduler	scheduler;
}	t_config;

typedef struct s_request
{
	long	key;
	long	seq;
	int		coder_id;
	int		compiles;
}	t_request;

typedef struct s_heap
{
	t_request	*data;
	t_request	*waiting;
	int			size;
	int			capacity;
}	t_heap;

typedef struct s_dongle
{
	pthread_mutex_t	mutex;
	int				taken;
	int				reserved;
	long			available_at;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	int				compiles;
	int				granted;
	long			last_compile;
	t_dongle		*first;
	t_dongle		*second;
	struct s_sim	*sim;
	pthread_t		thread;
}	t_coder;

typedef struct s_sim
{
	t_config		cfg;
	long			start;
	int				stop;
	int				dongles_ready;
	int				state_ready;
	int				log_ready;
	int				scheduler_ready;
	int				cond_ready;
	int				heap_ready;
	pthread_mutex_t	state;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	scheduler_mutex;
	pthread_cond_t	scheduler_cond;
	long			request_seq;
	t_heap			scheduler_queue;
	t_dongle		*dongles;
	t_coder			*coders;
}	t_sim;

int			parse_positive(const char *str, int *out);
int			parse_scheduler(const char *str, t_scheduler *out);
int			parse_args(int argc, char **argv, t_config *cfg);

int			init_sim(t_sim *sim);
int			run_simulation(t_sim *sim);
void		destroy_sim(t_sim *sim);

long		now_ms(void);
int			is_stopped(t_sim *sim);
void		set_stop(t_sim *sim);
void		wake_all(t_sim *sim);
void		precise_sleep(t_sim *sim, long ms);

void		log_state(t_sim *sim, int id, const char *msg);
void		log_compile(t_sim *sim, t_coder *c);

int			heap_init(t_heap *h, int capacity);
void		heap_free(t_heap *h);
int			heap_less(t_request *a, t_request *b);
void		heap_swap(t_request *a, t_request *b);
int			heap_push(t_heap *h, t_request r);
void		heap_sift_down(t_heap *h, int i);
t_request	heap_pop(t_heap *h);
int			heap_remove_coder(t_heap *h, int coder_id);

int			take_dongles(t_sim *sim, t_coder *c);
void		release_dongles(t_sim *sim, t_coder *c);
void		scheduler_tick(t_sim *sim);

long		get_deadline(t_sim *sim, t_coder *c);
int			resources_available(t_coder *c, long now);
void		reserve_resources(t_coder *c);
void		dispatch_locked(t_sim *sim);

void		*coder_routine(void *arg);
void		*monitor_routine(void *arg);

#endif
