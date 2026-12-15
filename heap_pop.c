/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_pop.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+   +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:10:08 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/12 21:30:00 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	heap_sift_down(t_heap *h, int i)
{
	int	left;
	int	smallest;

	while (1)
	{
		left = 2 * i + 1;
		smallest = i;
		if (left < h->size && heap_less(&h->data[left], &h->data[smallest]))
			smallest = left;
		if (left + 1 < h->size
			&& heap_less(&h->data[left + 1], &h->data[smallest]))
			smallest = left + 1;
		if (smallest == i)
			break ;
		heap_swap(&h->data[i], &h->data[smallest]);
		i = smallest;
	}
}

t_request	heap_pop(t_heap *h)
{
	t_request	top;

	top = h->data[0];
	h->size--;
	if (h->size > 0)
	{
		h->data[0] = h->data[h->size];
		heap_sift_down(h, 0);
	}
	return (top);
}

static void	heap_fix_after_remove(t_heap *h, int i)
{
	int	parent;

	if (i > 0)
	{
		parent = (i - 1) / 2;
		if (heap_less(&h->data[i], &h->data[parent]))
		{
			while (i > 0)
			{
				parent = (i - 1) / 2;
				if (!heap_less(&h->data[i], &h->data[parent]))
					break ;
				heap_swap(&h->data[i], &h->data[parent]);
				i = parent;
			}
			return ;
		}
	}
	heap_sift_down(h, i);
}

int	heap_remove_coder(t_heap *h, int coder_id)
{
	int	i;

	i = 0;
	while (i < h->size && h->data[i].coder_id != coder_id)
		i++;
	if (i == h->size)
		return (1);
	h->size--;
	if (i == h->size)
		return (0);
	h->data[i] = h->data[h->size];
	heap_fix_after_remove(h, i);
	return (0);
}
