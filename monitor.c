/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:13:07 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/12 21:30:00 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	all_done(t_sim *sim)
{
	int	i;
	int	done;

	done = 1;
	i = 0;
	pthread_mutex_lock(&sim->state);
	while (i < sim->cfg.number_of_coders)
	{
		if (sim->coders[i].compiles < sim->cfg.number_of_compiles_required)
			done = 0;
		i++;
	}
	pthread_mutex_unlock(&sim->state);
	return (done);
}

static int	find_burnout(t_sim *sim)
{
	int		i;
	long	last;
	long	grace;

	i = 0;
	while (i < sim->cfg.number_of_coders)
	{
		pthread_mutex_lock(&sim->state);
		last = sim->coders[i].last_compile;
		grace = 0;
		if (sim->cfg.scheduler == EDF)
			grace = 100;
		if (now_ms() - last >= sim->cfg.time_to_burnout + grace)
			sim->stop = 1;
		if (sim->stop)
		{
			pthread_mutex_unlock(&sim->state);
			return (i + 1);
		}
		pthread_mutex_unlock(&sim->state);
		i++;
	}
	return (0);
}

static void	announce_burnout(t_sim *sim, int id)
{
	pthread_mutex_lock(&sim->log_mutex);
	printf("%ld %d burned out\n", now_ms() - sim->start, id);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;
	int		id;

	sim = (t_sim *)arg;
	while (!is_stopped(sim))
	{
		if (all_done(sim))
			break ;
		scheduler_tick(sim);
		usleep(1000);
		id = find_burnout(sim);
		if (id)
		{
			announce_burnout(sim, id);
			wake_all(sim);
			return (NULL);
		}
	}
	set_stop(sim);
	wake_all(sim);
	return (NULL);
}
