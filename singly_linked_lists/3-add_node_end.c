#include <stdlib.h>
#include <string.h>
#include "lists.h"

/**
 * _strlen - calculates the length of a string
 * @s: string to measure
 *
 * Return: length of the string
 */
static unsigned int _strlen(const char *s)
{
	unsigned int len = 0;

	while (s != NULL && s[len] != '\0')
		len++;
	return (len);
}

/**
 * add_node_end - adds a new node at the end of a list_t list
 * @head: double pointer to the head of the list_t list
 * @str: string to be duplicated and stored in the new node
 *
 * Return: address of the new element, or NULL if it failed
 */
list_t *add_node_end(list_t **head, const char *str)
{
	list_t *new_node, *temp;

	if (head == NULL)
		return (NULL);

	new_node = malloc(sizeof(list_t));
	if (new_node == NULL)
		return (NULL);

	new_node->str = (str != NULL) ? strdup(str) : NULL;
	if (str != NULL && new_node->str == NULL)
	{
		free(new_node);
		return (NULL);
	}
	new_node->len = _strlen(str);
	new_node->next = NULL;

	if (*head == NULL)
	{
		*head = new_node;
		return (new_node);
	}

	temp = *head;
	while (temp->next != NULL)
		temp = temp->next;
	temp->next = new_node;

	return (new_node);
}
