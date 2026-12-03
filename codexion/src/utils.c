/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

long long	now_us(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((long long)tv.tv_sec * 1000000 + tv.tv_usec);
}

int	is_stopped(t_sim *sim)
{
	int	stop;

	pthread_mutex_lock(&sim->stop_mtx);
	stop = sim->stop;
	pthread_mutex_unlock(&sim->stop_mtx);
	return (stop);
}

void	set_stop(t_sim *sim)
{
	pthread_mutex_lock(&sim->stop_mtx);
	sim->stop = 1;
	pthread_mutex_unlock(&sim->stop_mtx);
}

void	log_state(t_coder *c, const char *msg)
{
	t_sim		*sim;
	long long	ts;

	sim = c->sim;
	pthread_mutex_lock(&sim->log_mtx);
	if (!is_stopped(sim))
	{
		ts = (now_us() - sim->start) / 1000;
		printf("%lld %d %s\n", ts, c->id, msg);
	}
	pthread_mutex_unlock(&sim->log_mtx);
}

void	smart_sleep(t_sim *sim, long long duration)
{
	long long	end;
	long long	left;

	end = now_us() + duration;
	while (!is_stopped(sim))
	{
		left = end - now_us();
		if (left <= 0)
			return ;
		if (left > 500)
			left = 500;
		usleep(left);
	}
}
