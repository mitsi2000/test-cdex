/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:09:18 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/16 00:30:16 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	begin_compile(t_coder *c);

static void	complete_compile(t_coder *c);

static void	*lonely_coder(t_coder *c)
{
	if (take_dongles(c->sim, c) == 0)
	{
		log_state(c->sim, c->id, "has taken a dongle");
		while (!is_stopped(c->sim))
			usleep(500);
		release_dongles(c->sim, c);
	}
	return (NULL);
}

static int	begin_compile(t_coder *c)
{
	t_sim	*sim;
	long	now;
	int		valid;

	sim = c->sim;
	valid = 1;
	pthread_mutex_lock(&sim->state);
	now = now_ms();
	if (now - c->last_compile >= sim->cfg.time_to_burnout)
		valid = 0;
	else
		c->last_compile = now;
	pthread_mutex_unlock(&sim->state);
	return (valid);
}

static void	do_compile(t_coder *c)
{
	t_sim	*sim;

	sim = c->sim;
	if (!begin_compile(c))
		return ;
	log_compile(sim, c);
	precise_sleep(sim, sim->cfg.time_to_compile);
	release_dongles(sim, c);
	complete_compile(c);
}

static void	complete_compile(t_coder *c)
{
	t_sim	*sim;

	sim = c->sim;
	pthread_mutex_lock(&sim->state);
	c->compiles++;
	pthread_mutex_unlock(&sim->state);
}

void	*coder_routine(void *arg)
{
	t_coder	*c;
	t_sim	*sim;

	c = (t_coder *)arg;
	sim = c->sim;
	if (c->first == c->second)
		return (lonely_coder(c));
	if (c->id % 2 == 0)
		usleep(5000);
	while (!is_stopped(sim))
	{
		if (take_dongles(sim, c))
			break ;
		do_compile(c);
		if (is_stopped(sim))
			break ;
		log_state(sim, c->id, "is debugging");
		precise_sleep(sim, sim->cfg.time_to_debug);
		if (is_stopped(sim))
			break ;
		log_state(sim, c->id, "is refactoring");
		precise_sleep(sim, sim->cfg.time_to_refactor);
	}
	return (NULL);
}
