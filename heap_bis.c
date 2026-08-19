/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_bis.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rfeghali <rfeghali@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/19 16:18:12 by rfeghali          #+#    #+#             */
/*   Updated: 2026/08/19 17:11:44 by rfeghali         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	heap_push(t_heap *heap, t_request *req, t_scheduler sched)
{
	if (heap->size >= HEAP_CAPACITY)
		return (-1);
	heap->data[heap->size] = req;
	heap->size++;
	sift_up(heap, heap->size - 1, sched);
	return (0);
}

t_request	*heap_peek(t_heap *heap)
{
	if (heap->size == 0)
		return (NULL);
	return (heap->data[0]);
}

void	heap_pop(t_heap *heap, t_scheduler sched)
{
	if (heap->size == 0)
		return ;
	heap->data[0] = heap->data[heap->size - 1];
	heap->size--;
	if (heap->size > 0)
		sift_down(heap, 0, sched);
}

void	heap_rm(t_heap *heap, t_request *req, t_scheduler sched)
{
	int	i;

	i = 0;
	while (i < heap->size && heap->data[i] != req)
		i++;
	if (i == heap->size)
		return ;
	heap->data[i] = heap->data[heap->size - 1];
	heap->size--;
	if (i < heap->size)
	{
		sift_down(heap, i, sched);
		sift_up(heap, i, sched);
	}
}
