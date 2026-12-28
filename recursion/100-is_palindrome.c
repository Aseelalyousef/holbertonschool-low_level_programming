#include "main.h"

/**
 * _strlen_pal - recursively finds the length of a string
 * @s: pointer to the string
 *
 * Return: length of the string
 */
int _strlen_pal(char *s)
{
	if (*s == '\0')
		return (0);

	return (1 + _strlen_pal(s + 1));
}

/**
 * _check_pal - recursively checks if characters mirror from both ends
 * @s: pointer to the string
 * @left: left index
 * @right: right index
 *
 * Return: 1 if palindrome, 0 otherwise
 */
int _check_pal(char *s, int left, int right)
{
	if (left >= right)
		return (1);
	if (s[left] != s[right])
		return (0);

	return (_check_pal(s, left + 1, right - 1));
}

/**
 * is_palindrome - returns 1 if a string is a palindrome and 0 if not
 * @s: pointer to the string
 *
 * Return: 1 if palindrome, 0 otherwise
 */
int is_palindrome(char *s)
{
	int len;

	if (*s == '\0')
		return (1);

	len = _strlen_pal(s);
	return (_check_pal(s, 0, len - 1));
}
