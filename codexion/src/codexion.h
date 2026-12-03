/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

# define MODE_FIFO 0
# define MODE_EDF 1
# define MAX_ARG 2147483647
# define QUEUE_CAP 2
# define SAFETY_US 10000
# define WAIT_US 500

typedef struct s_req
{
	long long		key;
	long long		seq;
	long long		deadline;
	int				id;
	struct s_coder	*owner;
}	t_req;

typedef struct s_heap
{
	t_req	*data;
	int		size;
	int		cap;
}	t_heap;

typedef struct s_dongle
{
	pthread_mutex_t	mtx;
	pthread_cond_t	cond;
	int				taken;
	long long		free_at;
	t_heap			queue;
}	t_dongle;

typedef struct s_coder
{
	int				id;
	pthread_t		thread;
	pthread_mutex_t	mtx;
	long long		last_compile;
	int				compiles;
	t_dongle		*first;
	t_dongle		*second;
	t_dongle		*locks[4];
	int				nlocks;
	t_req			req;
	struct s_sim	*sim;
}	t_coder;

typedef struct s_sim
{
	int				n;
	long long		t_burnout;
	long long		t_compile;
	long long		t_debug;
	long long		t_refactor;
	int				required;
	long long		cooldown;
	int				mode;
	long long		start;
	int				stop;
	long long		seq;
	int				nd_init;
	int				nc_init;
	pthread_mutex_t	stop_mtx;
	pthread_mutex_t	log_mtx;
	pthread_mutex_t	seq_mtx;
	t_dongle		*dongles;
	t_coder			*coders;
	pthread_t		monitor;
}	t_sim;

/* parse.c */
int			print_error(const char *msg);
int			parse_args(t_sim *sim, int ac, char **av);

/* init.c */
int			init_sim(t_sim *sim);
void		cleanup_sim(t_sim *sim);

/* heap.c */
int			heap_less(t_req *a, t_req *b);
void		heap_push(t_heap *h, t_req r);
void		heap_remove(t_heap *h, int id);

/* arbiter.c */
void		build_lockset(t_sim *sim, t_coder *c, int i);
int			is_ready(t_coder *c);

/* dongle.c */
int			take_dongles(t_coder *c);

/* coder.c */
void		release_dongle(t_sim *sim, t_dongle *d);
void		*coder_routine(void *arg);

/* monitor.c */
void		*monitor_routine(void *arg);
void		wake_all(t_sim *sim);

/* utils.c */
long long	now_us(void);
int			is_stopped(t_sim *sim);
void		set_stop(t_sim *sim);
void		log_state(t_coder *c, const char *msg);
void		smart_sleep(t_sim *sim, long long duration);

#endif
