#include "codexion.h"

/*
** Plain singly-linked FIFO list. Arrival order is priority order, so no
** comparisons are ever needed here - that's the whole point of keeping
** FIFO off the heap: O(1) push, O(1) peek, natural in-order traversal.
*/

void	list_push_tail(t_list *list, t_request *req)
{
	req->next = NULL;
	if (list->tail)
		list->tail->next = req;
	else
		list->head = req;
	list->tail = req;
}

t_request	*list_peek_head(t_fifo_list *list)
{
	return (list->head);
}

void	list_remove(t_fifo_list *list, t_request *req)
{
	t_request	*cur;
	t_request	*prev;

	prev = NULL;
	cur = list->head;
	while (cur)
	{
		if (cur == req)
		{
			if (prev)
				prev->next = cur->next;
			else
				list->head = cur->next;
			if (list->tail == cur)
				list->tail = prev;
			cur->next = NULL;
			return ;
		}
		prev = cur;
		cur = cur->next;
	}
}
