#include <stdlib.h>
#include <string.h>
#include "store.h"

/**
 * store_init - initializes a session store
 * @st: pointer to store
 */
void store_init(store_t *st)
{
	if (st == NULL)
		return;

	st->head = NULL;
}

/**
 * store_add - adds a session to the store, taking ownership on success
 * @st: pointer to store
 * @s: session to add (destroyed on failure to prevent leaks)
 *
 * Return: 1 on success, 0 on failure
 */
int store_add(store_t *st, session_t *s)
{
	node_t *cur, *node;

	if (st == NULL || s == NULL || s->id == NULL)
	{
		session_destroy(s);
		return (0);
	}

	for (cur = st->head; cur != NULL; cur = cur->next)
	{
		if (cur->sess != NULL && cur->sess->id != NULL &&
				strcmp(cur->sess->id, s->id) == 0)
		{
			session_destroy(s);
			return (0);
		}
	}

	node = malloc(sizeof(node_t));
	if (node == NULL)
	{
		session_destroy(s);
		return (0);
	}

	node->sess = s;
	node->next = st->head;
	st->head = node;
	return (1);
}

/**
 * store_get - finds a session by id without transferring ownership
 * @st: pointer to store
 * @id: session identifier to search for
 *
 * Return: pointer to session if found, NULL otherwise
 */
session_t *store_get(store_t *st, const char *id)
{
	node_t *cur;

	if (st == NULL || id == NULL)
		return (NULL);

	for (cur = st->head; cur != NULL; cur = cur->next)
	{
		if (cur->sess != NULL && cur->sess->id != NULL &&
				strcmp(cur->sess->id, id) == 0)
			return (cur->sess);
	}

	return (NULL);
}

/**
 * store_delete - removes a session by id from the store
 * @st: pointer to store
 * @id: session identifier to remove
 * @out: if non-NULL, receives ownership of the removed session;
 *       if NULL, the session is destroyed immediately
 *
 * Return: 1 if found and removed, 0 otherwise
 */
int store_delete(store_t *st, const char *id, session_t **out)
{
	node_t *cur, *prev = NULL;

	if (st == NULL || id == NULL)
		return (0);

	for (cur = st->head; cur != NULL; prev = cur, cur = cur->next)
	{
		if (cur->sess != NULL && cur->sess->id != NULL &&
				strcmp(cur->sess->id, id) == 0)
		{
			if (prev == NULL)
				st->head = cur->next;
			else
				prev->next = cur->next;

			if (out != NULL)
				*out = cur->sess;
			else
				session_destroy(cur->sess);

			cur->sess = NULL;
			cur->next = NULL;
			free(cur);
			return (1);
		}
	}

	return (0);
}

/**
 * store_destroy - frees all nodes and sessions, leaving store empty/reusable
 * @st: pointer to store
 */
void store_destroy(store_t *st)
{
	node_t *cur, *next;

	if (st == NULL)
		return;

	cur = st->head;
	while (cur != NULL)
	{
		next = cur->next;
		if (cur->sess != NULL)
			session_destroy(cur->sess);
		cur->sess = NULL;
		cur->next = NULL;
		free(cur);
		cur = next;
	}

	st->head = NULL;
}
