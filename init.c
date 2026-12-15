/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:10:27 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/15 00:12:25 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongles(t_sim *sim)
{
	int	i;

	sim->dongles = malloc(sim->cfg.number_of_coders * sizeof(t_dongle));
	if (!sim->dongles)
		return (1);
	memset(sim->dongles, 0, sim->cfg.number_of_coders * sizeof(t_dongle));
	i = 0;
	while (i < sim->cfg.number_of_coders)
	{
		if (pthread_mutex_init(&sim->dongles[i].mutex, NULL) != 0)
			return (1);
		sim->dongles_ready++;
		sim->dongles[i].taken = 0;
		sim->dongles[i].available_at = 0;
		i++;
	}
	return (0);
}

static void	assign_dongles(t_sim *sim, t_coder *c, int i)
{
	int	left;
	int	right;

	left = i;
	right = (i + 1) % sim->cfg.number_of_coders;
	if (left < right)
	{
		c->first = &sim->dongles[left];
		c->second = &sim->dongles[right];
	}
	else
	{
		c->first = &sim->dongles[right];
		c->second = &sim->dongles[left];
	}
}

static int	init_coders(t_sim *sim)
{
	int	i;

	sim->coders = malloc(sim->cfg.number_of_coders * sizeof(t_coder));
	if (!sim->coders)
		return (1);
	memset(sim->coders, 0, sim->cfg.number_of_coders * sizeof(t_coder));
	i = 0;
	while (i < sim->cfg.number_of_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].last_compile = sim->start;
		sim->coders[i].sim = sim;
		assign_dongles(sim, &sim->coders[i], i);
		i++;
	}
	return (0);
}

int	init_sim(t_sim *sim)
{
	sim->start = now_ms();
	if (pthread_mutex_init(&sim->state, NULL) != 0)
		return (1);
	sim->state_ready = 1;
	if (pthread_mutex_init(&sim->log_mutex, NULL) != 0)
		return (1);
	sim->log_ready = 1;
	if (pthread_mutex_init(&sim->scheduler_mutex, NULL) != 0)
		return (1);
	sim->scheduler_ready = 1;
	if (pthread_cond_init(&sim->scheduler_cond, NULL) != 0)
		return (1);
	sim->cond_ready = 1;
	sim->heap_ready = 1;
	if (heap_init(&sim->scheduler_queue, sim->cfg.number_of_coders))
		return (1);
	if (init_dongles(sim) || init_coders(sim))
		return (1);
	return (0);
}
