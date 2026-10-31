/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Config.cpp		                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <string>

#define MAXPORT 65535

class Config
{
	public:
		int			porta; 	// 0 a MAXPORT
		std::string	host;	// 0.0.0.0
};

class ServerConfig
{
	public:
		Config	configs[MAXPORT];
		int		CantServers; // 0 a MAXPORT
};
