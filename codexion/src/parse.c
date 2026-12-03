/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	print_error(const char *msg)
{
	fprintf(stderr, "Error: %s\n", msg);
	return (0);
}

static int	parse_num(const char *s, long long *out)
{
	long long	val;
	int			i;

	i = 0;
	val = 0;
	if (s[i] == '+')
		i++;
	if (!s[i])
		return (0);
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (0);
		val = val * 10 + (s[i] - '0');
		if (val > MAX_ARG)
			return (0);
		i++;
	}
	*out = val;
	return (1);
}

static void	fill_sim(t_sim *sim, long long *v)
{
	sim->n = (int)v[0];
	sim->t_burnout = v[1] * 1000;
	sim->t_compile = v[2] * 1000;
	sim->t_debug = v[3] * 1000;
	sim->t_refactor = v[4] * 1000;
	sim->required = (int)v[5];
	sim->cooldown = v[6] * 1000;
}

int	parse_args(t_sim *sim, int ac, char **av)
{
	long long	v[7];
	int			i;

	if (ac != 9)
		return (print_error("usage: ./codexion number_of_coders "
				"time_to_burnout time_to_compile time_to_debug "
				"time_to_refactor number_of_compiles_required "
				"dongle_cooldown scheduler"));
	i = 0;
	while (i < 7)
	{
		if (!parse_num(av[i + 1], &v[i]))
			return (print_error("arguments must be non-negative integers"));
		i++;
	}
	if (v[0] < 1)
		return (print_error("number_of_coders must be at least 1"));
	if (strcmp(av[8], "fifo") == 0)
		sim->mode = MODE_FIFO;
	else if (strcmp(av[8], "edf") == 0)
		sim->mode = MODE_EDF;
	else
		return (print_error("scheduler must be exactly 'fifo' or 'edf'"));
	fill_sim(sim, v);
	return (1);
}
