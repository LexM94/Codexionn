/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	wake_all(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->n)
	{
		pthread_mutex_lock(&sim->dongles[i].mtx);
		pthread_cond_broadcast(&sim->dongles[i].cond);
		pthread_mutex_unlock(&sim->dongles[i].mtx);
		i++;
	}
}

static void	announce_burnout(t_sim *sim, t_coder *c)
{
	long long	ts;

	pthread_mutex_lock(&sim->log_mtx);
	set_stop(sim);
	ts = (now_us() - sim->start) / 1000;
	printf("%lld %d burned out\n", ts, c->id);
	pthread_mutex_unlock(&sim->log_mtx);
}

static int	check_coder(t_sim *sim, t_coder *c, int *all_done)
{
	long long	last;
	int			count;

	pthread_mutex_lock(&c->mtx);
	last = c->last_compile;
	count = c->compiles;
	pthread_mutex_unlock(&c->mtx);
	if (count < sim->required)
		*all_done = 0;
	if (now_us() - last > sim->t_burnout)
	{
		announce_burnout(sim, c);
		return (1);
	}
	return (0);
}

static int	monitor_pass(t_sim *sim)
{
	int	i;
	int	all_done;

	i = 0;
	all_done = 1;
	while (i < sim->n)
	{
		if (check_coder(sim, &sim->coders[i], &all_done))
			return (1);
		i++;
	}
	if (all_done)
	{
		set_stop(sim);
		return (1);
	}
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	while (!monitor_pass(sim))
		usleep(500);
	wake_all(sim);
	return (NULL);
}
