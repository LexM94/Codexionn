/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   arbiter.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	add_lock(t_coder *c, t_dongle *d)
{
	int	i;
	int	j;

	i = 0;
	while (i < c->nlocks && c->locks[i] < d)
		i++;
	if (i < c->nlocks && c->locks[i] == d)
		return ;
	j = c->nlocks;
	while (j > i)
	{
		c->locks[j] = c->locks[j - 1];
		j--;
	}
	c->locks[i] = d;
	c->nlocks++;
}

void	build_lockset(t_sim *sim, t_coder *c, int i)
{
	int	n;

	n = sim->n;
	add_lock(c, &sim->dongles[(i + n - 1) % n]);
	add_lock(c, &sim->dongles[i]);
	add_lock(c, &sim->dongles[(i + 1) % n]);
	add_lock(c, &sim->dongles[(i + 2) % n]);
}

static int	usable(t_dongle *d, long long now)
{
	return (!d->taken && now >= d->free_at);
}

static int	queue_allows(t_coder *c, t_dongle *d, long long now)
{
	int			i;
	t_req		*r;
	t_dongle	*other;
	long long	finish;

	finish = now + c->sim->t_compile + c->sim->cooldown + SAFETY_US;
	i = 0;
	while (i < d->queue.size)
	{
		r = &d->queue.data[i];
		if (r->owner != c && heap_less(r, &c->req))
		{
			other = r->owner->first;
			if (other == d)
				other = r->owner->second;
			if (usable(other, now) || r->deadline <= finish)
				return (0);
		}
		i++;
	}
	return (1);
}

int	is_ready(t_coder *c)
{
	long long	now;

	now = now_us();
	if (!usable(c->first, now) || !usable(c->second, now))
		return (0);
	return (queue_allows(c, c->first, now)
		&& queue_allows(c, c->second, now));
}
