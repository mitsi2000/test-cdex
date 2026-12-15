/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:10:18 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/12 21:30:00 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_init(t_heap *h, int capacity)
{
	h->data = malloc(sizeof(t_request) * capacity);
	h->waiting = malloc(sizeof(t_request) * capacity);
	h->size = 0;
	h->capacity = capacity;
	return (h->data == NULL || h->waiting == NULL);
}

void	heap_free(t_heap *h)
{
	free(h->data);
	free(h->waiting);
	h->data = NULL;
	h->waiting = NULL;
	h->size = 0;
	h->capacity = 0;
}

int	heap_less(t_request *a, t_request *b)
{
	if (a->key != b->key)
		return (a->key < b->key);
	if (a->compiles != b->compiles)
		return (a->compiles < b->compiles);
	return (a->seq < b->seq);
}

void	heap_swap(t_request *a, t_request *b)
{
	t_request	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

int	heap_push(t_heap *h, t_request r)
{
	int	i;
	int	parent;

	if (h->size >= h->capacity)
		return (1);
	i = h->size++;
	h->data[i] = r;
	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!heap_less(&h->data[i], &h->data[parent]))
			break ;
		heap_swap(&h->data[i], &h->data[parent]);
		i = parent;
	}
	return (0);
}
