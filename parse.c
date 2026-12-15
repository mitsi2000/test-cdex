/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parse.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:13:25 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/14 23:30:55 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	parse_positive(const char *str, int *out)
{
	int	res;
	int	i;

	if (!str || !str[0])
		return (1);
	res = 0;
	i = 0;
	while (str[i])
	{
		if (str[i] < '0' || str[i] > '9')
			return (1);
		if (res > (INT_MAX - (str[i] - '0')) / 10)
			return (1);
		res = res * 10 + (str[i] - '0');
		i++;
	}
	*out = res;
	return (0);
}

int	parse_scheduler(const char *str, t_scheduler *out)
{
	if (strcmp(str, "fifo") == 0)
		*out = FIFO;
	else if (strcmp(str, "edf") == 0)
		*out = EDF;
	else
		return (1);
	return (0);
}

static int	parse_numbers(char **argv, t_config *cfg)
{
	int	*fields[7];
	int	i;

	fields[0] = &cfg->number_of_coders;
	fields[1] = &cfg->time_to_burnout;
	fields[2] = &cfg->time_to_compile;
	fields[3] = &cfg->time_to_debug;
	fields[4] = &cfg->time_to_refactor;
	fields[5] = &cfg->number_of_compiles_required;
	fields[6] = &cfg->dongle_cooldown;
	i = 0;
	while (i < 7)
	{
		if (parse_positive(argv[i + 1], fields[i]))
		{
			fprintf(stderr, "error: invalid argument %d: '%s'\n",
				i + 1, argv[i + 1]);
			return (1);
		}
		i++;
	}
	return (0);
}

static int	check_ranges(t_config *cfg)
{
	if (cfg->number_of_coders < 1 || cfg->time_to_burnout < 1
		|| cfg->time_to_compile < 1 || cfg->time_to_debug < 1
		|| cfg->time_to_refactor < 1)
	{
		fprintf(stderr, "error: number_of_coders and all time_to_* "
			"values must be at least 1\n");
		return (1);
	}
	return (0);
}

int	parse_args(int argc, char **argv, t_config *cfg)
{
	if (argc != 9)
	{
		fprintf(stderr, "usage: ./codexion number_of_coders "
			"time_to_burnout time_to_compile time_to_debug "
			"time_to_refactor number_of_compiles_required "
			"dongle_cooldown scheduler\n");
		return (1);
	}
	if (parse_numbers(argv, cfg))
		return (1);
	if (parse_scheduler(argv[8], &cfg->scheduler))
	{
		fprintf(stderr, "error: scheduler must be 'fifo' or 'edf'\n");
		return (1);
	}
	return (check_ranges(cfg));
}
