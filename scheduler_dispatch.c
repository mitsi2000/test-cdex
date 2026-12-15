/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_dispatch.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 00:14:15 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/15 00:53:14 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long	get_deadline(t_sim *sim, t_coder *c)
{
	long	deadline;
	long	now;
	long	urgency;

	pthread_mutex_lock(&sim->state);
	deadline = c->last_compile + sim->cfg.time_to_burnout;
	pthread_mutex_unlock(&sim->state);
	if (sim->cfg.scheduler == EDF)
	{
		now = now_ms();
		urgency = sim->cfg.dongle_cooldown + sim->cfg.time_to_compile;
		urgency += sim->cfg.time_to_debug + sim->cfg.time_to_refactor + 500;
		if (deadline - now < urgency)
			deadline = now - 1000000;
	}
	return (deadline);
}

int	resources_available(t_coder *c, long now)
{
	t_dongle	*a;
	t_dongle	*b;
	int			available;

	a = c->first;
	b = c->second;
	pthread_mutex_lock(&a->mutex);
	if (a != b)
		pthread_mutex_lock(&b->mutex);
	if (a == b)
	{
		pthread_mutex_unlock(&a->mutex);
		return (0);
	}
	available = (!a->taken && now >= a->available_at);
	if (a != b)
		available = (available && !b->taken && now >= b->available_at);
	if (a != b)
		pthread_mutex_unlock(&b->mutex);
	pthread_mutex_unlock(&a->mutex);
	return (available);
}

void	reserve_resources(t_coder *c)
{
	t_dongle	*a;
	t_dongle	*b;

	a = c->first;
	b = c->second;
	pthread_mutex_lock(&a->mutex);
	if (a != b)
		pthread_mutex_lock(&b->mutex);
	a->taken = 1;
	if (a != b)
		b->taken = 1;
	if (a != b)
		pthread_mutex_unlock(&b->mutex);
	pthread_mutex_unlock(&a->mutex);
}

static void	requeue_waiting(t_sim *sim, int kept)
{
	t_request	req;
	t_coder		*c;

	while (kept > 0)
	{
		req = sim->scheduler_queue.waiting[--kept];
		c = &sim->coders[req.coder_id - 1];
		c->first->reserved = 0;
		c->second->reserved = 0;
		heap_push(&sim->scheduler_queue, req);
	}
}

static int	should_grant_urgent(t_sim *sim, t_coder *c)
{
	long	deadline;
	long	now;

	if (sim->cfg.scheduler != EDF)
		return (0);
	deadline = c->last_compile + sim->cfg.time_to_burnout;
	now = now_ms();
	if (now + sim->cfg.dongle_cooldown + sim->cfg.time_to_compile > deadline)
		return (1);
	return (0);
}

void	dispatch_locked(t_sim *sim)
{
	t_request	req;
	t_coder		*c;
	int			kept;

	kept = 0;
	while (sim->scheduler_queue.size > 0 && !is_stopped(sim))
	{
		req = heap_pop(&sim->scheduler_queue);
		c = &sim->coders[req.coder_id - 1];
		if (should_grant_urgent(sim, c))
		{
			reserve_resources(c);
			c->granted = 1;
			pthread_cond_broadcast(&sim->scheduler_cond);
			continue ;
		}
		if (!c->first->reserved && !c->second->reserved
			&& resources_available(c, now_ms()))
		{
			reserve_resources(c);
			c->granted = 1;
			pthread_cond_broadcast(&sim->scheduler_cond);
			continue ;
		}
		sim->scheduler_queue.waiting[kept++] = req;
	}
	requeue_waiting(sim, kept);
}
