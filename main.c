/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mitrakot <mitrakot@student.42antananari    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 17:12:59 by mitrakot          #+#    #+#             */
/*   Updated: 2026/12/14 23:31:19 by mitrakot         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_sim	sim;
	int		ret;

	memset(&sim, 0, sizeof(sim));
	if (parse_args(argc, argv, &sim.cfg))
		return (EXIT_FAILURE);
	if (init_sim(&sim))
	{
		fprintf(stderr, "error: initialization failed\n");
		destroy_sim(&sim);
		return (EXIT_FAILURE);
	}
	ret = run_simulation(&sim);
	destroy_sim(&sim);
	return (ret);
}
