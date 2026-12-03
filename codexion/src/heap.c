/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: amaillet <amaillet@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 12:00:00 by amaillet          #+#    #+#             */
/*   Updated: 2026/12/04 12:00:00 by amaillet         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_less(t_req *a, t_req *b)
{
	if (a->key != b->key)
		return (a->key < b->key);
	if (a->seq != b->seq)
		return (a->seq < b->seq);
	return (a->id < b->id);
}

static void	sift_up(t_heap *h, int i)
{
	int		parent;
	t_req	tmp;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!heap_less(&h->data[i], &h->data[parent]))
			return ;
		tmp = h->data[i];
		h->data[i] = h->data[parent];
		h->data[parent] = tmp;
		i = parent;
	}
}

static void	sift_down(t_heap *h, int i)
{
	int		best;
	int		child;
	t_req	tmp;

	while (1)
	{
		best = i;
		child = 2 * i + 1;
		if (child < h->size && heap_less(&h->data[child], &h->data[best]))
			best = child;
		child++;
		if (child < h->size && heap_less(&h->data[child], &h->data[best]))
			best = child;
		if (best == i)
			return ;
		tmp = h->data[i];
		h->data[i] = h->data[best];
		h->data[best] = tmp;
		i = best;
	}
}

void	heap_push(t_heap *h, t_req r)
{
	if (h->size >= h->cap)
		return ;
	h->data[h->size] = r;
	h->size++;
	sift_up(h, h->size - 1);
}

void	heap_remove(t_heap *h, int id)
{
	int	i;

	i = 0;
	while (i < h->size && h->data[i].id != id)
		i++;
	if (i >= h->size)
		return ;
	h->size--;
	if (i == h->size)
		return ;
	h->data[i] = h->data[h->size];
	sift_down(h, i);
	sift_up(h, i);
}
