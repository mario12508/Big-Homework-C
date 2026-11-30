#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "list.h"

void list_init(struct List *list, int element_size)
{
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    list->element_size = element_size;
}

void list_free(struct List *list)
{
    struct ListNode *node, *next;

    for (node = list->head; node != NULL; node = next) {
        next = node->next;
        free(node->data);
        free(node);
    }
    list_init(list, list->element_size);
}

int list_push(struct List *list, const void *element)
{
    struct ListNode *node;

    if (element == NULL || list->element_size <= 0 || list->count == INT_MAX)
        return 0;
    node = calloc(1, sizeof(*node));
    if (node == NULL)
        return 0;
    node->data = calloc(1, (unsigned int)list->element_size);
    if (node->data == NULL) {
        free(node);
        return 0;
    }
    memcpy(node->data, element, (unsigned int)list->element_size);
    node->next = NULL;

    if (list->tail == NULL)
        list->head = node;
    else
        list->tail->next = node;
    list->tail = node;
    list->count++;
    return 1;
}

const void *list_get(const struct List *list, int index)
{
    const struct ListNode *node;

    if (index < 0 || index >= list->count)
        return NULL;
    for (node = list->head; index > 0; index--)
        node = node->next;
    return node->data;
}

int list_remove(struct List *list, int index)
{
    struct ListNode *node, *previous;

    if (index < 0 || index >= list->count)
        return 0;
    previous = NULL;
    for (node = list->head; index > 0; index--) {
        previous = node;
        node = node->next;
    }
    if (previous == NULL)
        list->head = node->next;
    else
        previous->next = node->next;
    if (node == list->tail)
        list->tail = previous;

    free(node->data);
    free(node);
    list->count--;
    return 1;
}
