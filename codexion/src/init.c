/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongles(t_sim *sim)
{
	int			i;
	t_dongle	*d;

	sim->dongles = malloc(sizeof(t_dongle) * sim->n);
	if (!sim->dongles)
		return (0);
	memset(sim->dongles, 0, sizeof(t_dongle) * sim->n);
	i = 0;
	while (i < sim->n)
	{
		d = &sim->dongles[i];
		d->queue.data = malloc(sizeof(t_req) * QUEUE_CAP);
		if (!d->queue.data)
			return (0);
		d->queue.cap = QUEUE_CAP;
		pthread_mutex_init(&d->mtx, NULL);
		pthread_cond_init(&d->cond, NULL);
		sim->nd_init++;
		i++;
	}
	return (1);
}

static void	assign_dongles(t_sim *sim, t_coder *c, int i)
{
	int	right;

	right = (i + 1) % sim->n;
	if (right < i)
	{
		c->first = &sim->dongles[right];
		c->second = &sim->dongles[i];
	}
	else
	{
		c->first = &sim->dongles[i];
		c->second = &sim->dongles[right];
	}
}

static int	init_coders(t_sim *sim)
{
	int		i;
	t_coder	*c;

	sim->coders = malloc(sizeof(t_coder) * sim->n);
	if (!sim->coders)
		return (0);
	memset(sim->coders, 0, sizeof(t_coder) * sim->n);
	i = 0;
	while (i < sim->n)
	{
		c = &sim->coders[i];
		c->id = i + 1;
		c->sim = sim;
		assign_dongles(sim, c, i);
		build_lockset(sim, c, i);
		pthread_mutex_init(&c->mtx, NULL);
		sim->nc_init++;
		i++;
	}
	return (1);
}

int	init_sim(t_sim *sim)
{
	pthread_mutex_init(&sim->stop_mtx, NULL);
	pthread_mutex_init(&sim->log_mtx, NULL);
	pthread_mutex_init(&sim->seq_mtx, NULL);
	if (!init_dongles(sim) || !init_coders(sim))
		return (print_error("allocation failed"));
	return (1);
}

void	cleanup_sim(t_sim *sim)
{
	int	i;

	i = 0;
	while (sim->dongles && i < sim->n)
	{
		free(sim->dongles[i].queue.data);
		if (i < sim->nd_init)
		{
			pthread_mutex_destroy(&sim->dongles[i].mtx);
			pthread_cond_destroy(&sim->dongles[i].cond);
		}
		i++;
	}
	i = 0;
	while (i < sim->nc_init)
		pthread_mutex_destroy(&sim->coders[i++].mtx);
	free(sim->dongles);
	free(sim->coders);
	pthread_mutex_destroy(&sim->stop_mtx);
	pthread_mutex_destroy(&sim->log_mtx);
	pthread_mutex_destroy(&sim->seq_mtx);
}
