/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 16:17:02 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 16:17:19 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	request_less_than(t_request *a, t_request *b, t_scheduler sched)
{
	if (sched == EDF && a->deadline != b->deadline)
		return (a->deadline < b->deadline);
	return (a->seq < b->seq);
}

static void	swap_requests(t_heap *heap, int i, int j)
{
	t_request	*temp;

	temp = heap->data[i];
	heap->data[i] = heap->data[j];
	heap->data[j] = temp;
}

void	sift_up(t_heap *heap, int index, t_scheduler sched)
{
	int	parent;

	while (index > 0)
	{
		parent = (index - 1) / 2;
		if (!request_less_than(heap->data[index], heap->data[parent], sched))
			break ;
		swap_requests(heap, index, parent);
		index = parent;
	}
}

void	sift_down(t_heap *heap, int index, t_scheduler sched)
{
	int	left;
	int	right;
	int	smallest;

	while (1)
	{
		left = index * 2 + 1;
		right = index * 2 + 2;
		smallest = index;
		if (left < heap->size
			&& request_less_than(heap->data[left], heap->data[smallest], sched))
			smallest = left;
		if (right < heap->size
			&& request_less_than(heap->data[right],
				heap->data[smallest], sched))
			smallest = right;
		if (smallest == index)
			break ;
		swap_requests(heap, index, smallest);
		index = smallest;
	}
}

void	heap_init(t_heap *heap)
{
	heap->size = 0;
}
