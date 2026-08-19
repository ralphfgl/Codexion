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

static void	sift_up(t_heap *heap, int index, t_scheduler sched)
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

static void	sift_down(t_heap *heap, int index, t_scheduler sched)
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

void	heap_destroy(t_heap *heap)
{
	heap->size = 0;
}

int	heap_push(t_heap *heap, t_request *req, t_scheduler sched)
{
	// might need to change this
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

void	heap_remove(t_heap *heap, t_request *req, t_scheduler sched)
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
