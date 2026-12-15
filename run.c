/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   run.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:13:31 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/14 23:31:11 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	join_coders(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

int	run_simulation(t_sim *sim)
{
	int			i;
	int			n;
	pthread_t	monitor;

	n = sim->cfg.number_of_coders;
	if (sim->cfg.number_of_compiles_required == 0)
		return (0);
	i = 0;
	while (i < n && pthread_create(&sim->coders[i].thread, NULL,
			coder_routine, &sim->coders[i]) == 0)
		i++;
	if (i < n || pthread_create(&monitor, NULL, monitor_routine, sim) != 0)
	{
		set_stop(sim);
		wake_all(sim);
		join_coders(sim, i);
		return (1);
	}
	pthread_join(monitor, NULL);
	join_coders(sim, n);
	return (0);
}

void	destroy_sim(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->dongles_ready)
	{
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		i++;
	}
	free(sim->dongles);
	free(sim->coders);
	if (sim->heap_ready)
		heap_free(&sim->scheduler_queue);
	if (sim->cond_ready)
		pthread_cond_destroy(&sim->scheduler_cond);
	if (sim->scheduler_ready)
		pthread_mutex_destroy(&sim->scheduler_mutex);
	if (sim->log_ready)
		pthread_mutex_destroy(&sim->log_mutex);
	if (sim->state_ready)
		pthread_mutex_destroy(&sim->state);
}
