/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:10:50 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/14 23:31:22 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_state(t_sim *sim, int id, const char *msg)
{
	pthread_mutex_lock(&sim->log_mutex);
	if (!is_stopped(sim))
		printf("%ld %d %s\n", now_ms() - sim->start, id, msg);
	pthread_mutex_unlock(&sim->log_mutex);
}

void	log_compile(t_sim *sim, t_coder *c)
{
	long	t;
	int		stopped;

	pthread_mutex_lock(&sim->log_mutex);
	pthread_mutex_lock(&sim->state);
	stopped = sim->stop;
	if (!stopped)
		c->last_compile = now_ms();
	t = c->last_compile - sim->start;
	pthread_mutex_unlock(&sim->state);
	if (!stopped)
	{
		printf("%ld %d has taken a dongle\n", t, c->id);
		printf("%ld %d has taken a dongle\n", t, c->id);
		printf("%ld %d is compiling\n", t, c->id);
	}
	pthread_mutex_unlock(&sim->log_mutex);
}
