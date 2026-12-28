#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - creates a new session with owned copies of id and data
 * @id: session identifier string
 * @uid: user identifier
 * @data: initial data buffer (may be NULL if data_len is 0)
 * @data_len: length of data buffer
 *
 * Return: pointer to newly allocated session, or NULL on failure
 */
session_t *session_create(const char *id, unsigned int uid,
		const unsigned char *data, size_t data_len)
{
	session_t *s;

	if (id == NULL || (data == NULL && data_len > 0))
		return (NULL);

	s = malloc(sizeof(session_t));
	if (s == NULL)
		return (NULL);

	s->id = strdup(id);
	if (s->id == NULL)
	{
		free(s);
		return (NULL);
	}

	s->uid = uid;
	s->data = NULL;
	s->data_len = 0;

	if (data_len > 0)
	{
		s->data = malloc(data_len);
		if (s->data == NULL)
		{
			free(s->id);
			free(s);
			return (NULL);
		}
		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	}

	return (s);
}

/**
 * session_set_data - safely updates or clears a session's data buffer
 * @s: pointer to session
 * @data: new data buffer (NULL or data_len == 0 clears the buffer)
 * @data_len: length of new data buffer
 *
 * Return: 1 on success, 0 on failure
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (s == NULL)
		return (0);

	if (data == NULL || data_len == 0)
	{
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return (1);
	}

	tmp = realloc(s->data, data_len);
	if (tmp == NULL)
		return (0);

	memcpy(tmp, data, data_len);
	s->data = tmp;
	s->data_len = data_len;
	return (1);
}

/**
 * session_destroy - frees all memory owned by a session
 * @s: pointer to session to destroy
 */
void session_destroy(session_t *s)
{
	if (s == NULL)
		return;

	free(s->id);
	free(s->data);
	free(s);
}
