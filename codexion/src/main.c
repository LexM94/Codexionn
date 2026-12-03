/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	start_coders(t_sim *sim)
{
	int		i;
	t_coder	*c;

	i = 0;
	while (i < sim->n)
	{
		sim->coders[i].last_compile = sim->start;
		i++;
	}
	i = 0;
	while (i < sim->n)
	{
		c = &sim->coders[i];
		if (pthread_create(&c->thread, NULL, coder_routine, c) != 0)
			return (i);
		i++;
	}
	return (i);
}

static int	run(t_sim *sim)
{
	int	created;
	int	ok;

	ok = 1;
	sim->start = now_us();
	created = start_coders(sim);
	if (created != sim->n
		|| pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
	{
		ok = print_error("thread creation failed");
		set_stop(sim);
		wake_all(sim);
	}
	else
		pthread_join(sim->monitor, NULL);
	while (created > 0)
	{
		created--;
		pthread_join(sim->coders[created].thread, NULL);
	}
	return (ok);
}

int	main(int ac, char **av)
{
	t_sim	sim;
	int		ok;

	memset(&sim, 0, sizeof(t_sim));
	if (!parse_args(&sim, ac, av))
		return (1);
	ok = init_sim(&sim);
	if (ok)
		ok = run(&sim);
	cleanup_sim(&sim);
	if (!ok)
		return (1);
	return (0);
}
