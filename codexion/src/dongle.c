/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	lock_from(t_coder *c, int from)
{
	int	i;

	i = from;
	while (i < c->nlocks)
	{
		pthread_mutex_lock(&c->locks[i]->mtx);
		i++;
	}
}

static void	unlock_from(t_coder *c, int from)
{
	int	i;

	i = c->nlocks - 1;
	while (i >= from)
	{
		pthread_mutex_unlock(&c->locks[i]->mtx);
		i--;
	}
}

static void	wait_dongle(t_dongle *d)
{
	struct timespec	ts;
	long long		target;

	target = now_us() + WAIT_US;
	ts.tv_sec = target / 1000000;
	ts.tv_nsec = (target % 1000000) * 1000;
	pthread_cond_timedwait(&d->cond, &d->mtx, &ts);
}

static int	wait_turn(t_coder *c)
{
	while (!is_stopped(c->sim) && !is_ready(c))
	{
		unlock_from(c, 1);
		wait_dongle(c->locks[0]);
		lock_from(c, 1);
	}
	if (is_stopped(c->sim))
		return (0);
	heap_remove(&c->first->queue, c->id);
	heap_remove(&c->second->queue, c->id);
	c->first->taken = 1;
	c->second->taken = 1;
	pthread_cond_broadcast(&c->first->cond);
	pthread_cond_broadcast(&c->second->cond);
	return (1);
}

int	take_dongles(t_coder *c)
{
	int	ok;

	if (c->first == c->second)
	{
		log_state(c, "has taken a dongle");
		while (!is_stopped(c->sim))
			usleep(500);
		return (0);
	}
	lock_from(c, 0);
	heap_push(&c->first->queue, c->req);
	heap_push(&c->second->queue, c->req);
	ok = wait_turn(c);
	unlock_from(c, 0);
	if (!ok)
		return (0);
	log_state(c, "has taken a dongle");
	log_state(c, "has taken a dongle");
	return (1);
}
