/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	release_dongle(t_sim *sim, t_dongle *d)
{
	pthread_mutex_lock(&d->mtx);
	d->taken = 0;
	d->free_at = now_us() + sim->cooldown;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mtx);
}

static void	make_request(t_coder *c)
{
	t_sim	*sim;

	sim = c->sim;
	pthread_mutex_lock(&sim->seq_mtx);
	c->req.seq = sim->seq;
	sim->seq++;
	pthread_mutex_unlock(&sim->seq_mtx);
	c->req.id = c->id;
	c->req.owner = c;
	pthread_mutex_lock(&c->mtx);
	c->req.deadline = c->last_compile + sim->t_burnout;
	pthread_mutex_unlock(&c->mtx);
	c->req.key = c->req.seq;
	if (sim->mode == MODE_EDF)
		c->req.key = c->req.deadline;
}

static void	do_compile(t_coder *c)
{
	pthread_mutex_lock(&c->mtx);
	c->last_compile = now_us();
	pthread_mutex_unlock(&c->mtx);
	log_state(c, "is compiling");
	smart_sleep(c->sim, c->sim->t_compile);
	pthread_mutex_lock(&c->mtx);
	c->compiles++;
	pthread_mutex_unlock(&c->mtx);
}

void	*coder_routine(void *arg)
{
	t_coder	*c;

	c = (t_coder *)arg;
	while (!is_stopped(c->sim))
	{
		make_request(c);
		if (!take_dongles(c))
			break ;
		do_compile(c);
		release_dongle(c->sim, c->second);
		release_dongle(c->sim, c->first);
		log_state(c, "is debugging");
		smart_sleep(c->sim, c->sim->t_debug);
		log_state(c, "is refactoring");
		smart_sleep(c->sim, c->sim->t_refactor);
	}
	return (NULL);
}
