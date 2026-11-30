#ifndef LIST_H
#define LIST_H

struct ListNode {
    void *data;
    struct ListNode *next;
};

/* Односвязный список однотипных значений. Список владеет узлами и их данными. */
struct List {
    struct ListNode *head;
    struct ListNode *tail;
    int count;
    int element_size;
};

/* Инициализирует новый список. Размер элемента должен быть положительным. */
void list_init(struct List *list, int element_size);
void list_free(struct List *list);

/* Добавляет копию значения в конец. При неудаче список не меняется. */
int list_push(struct List *list, const void *element);

/* Индексы начинаются с нуля. Указатель действителен до удаления элемента. */
const void *list_get(const struct List *list, int index);
int list_remove(struct List *list, int index);

#endif
