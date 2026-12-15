/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:09:54 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/14 23:57:26 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	wait_for_grant(t_sim *sim, t_coder *c)
{
	while (!is_stopped(sim) && !c->granted)
	{
		dispatch_locked(sim);
		if (!c->granted && !is_stopped(sim))
			pthread_cond_wait(&sim->scheduler_cond, &sim->scheduler_mutex);
	}
	if (!c->granted)
		heap_remove_coder(&sim->scheduler_queue, c->id);
	return (!c->granted);
}

int	take_dongles(t_sim *sim, t_coder *c)
{
	t_request	req;

	req.key = 0;
	if (sim->cfg.scheduler == EDF)
		req.key = get_deadline(sim, c);
	pthread_mutex_lock(&sim->scheduler_mutex);
	req.seq = sim->request_seq++;
	req.coder_id = c->id;
	req.compiles = c->compiles;
	c->granted = 0;
	if (heap_push(&sim->scheduler_queue, req))
	{
		pthread_mutex_unlock(&sim->scheduler_mutex);
		return (1);
	}
	if (wait_for_grant(sim, c))
	{
		pthread_mutex_unlock(&sim->scheduler_mutex);
		return (1);
	}
	pthread_mutex_unlock(&sim->scheduler_mutex);
	return (0);
}

void	release_dongles(t_sim *sim, t_coder *c)
{
	t_dongle	*a;
	t_dongle	*b;

	a = c->first;
	b = c->second;
	pthread_mutex_lock(&sim->scheduler_mutex);
	pthread_mutex_lock(&a->mutex);
	if (a != b)
		pthread_mutex_lock(&b->mutex);
	a->taken = 0;
	a->available_at = now_ms() + sim->cfg.dongle_cooldown;
	if (a != b)
	{
		b->taken = 0;
		b->available_at = now_ms() + sim->cfg.dongle_cooldown;
		pthread_mutex_unlock(&b->mutex);
	}
	pthread_mutex_unlock(&a->mutex);
	dispatch_locked(sim);
	pthread_cond_broadcast(&sim->scheduler_cond);
	pthread_mutex_unlock(&sim->scheduler_mutex);
}

void	scheduler_tick(t_sim *sim)
{
	pthread_mutex_lock(&sim->scheduler_mutex);
	dispatch_locked(sim);
	pthread_mutex_unlock(&sim->scheduler_mutex);
}
