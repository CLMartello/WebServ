/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   EventLoop.cpp                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Network/NetworkManage.hpp"

int	main(int argv, char* argc[])
{
	// Parsing ade
	ServerConfig conf = ServerConfig();

	// Network frnicola
	NetworkManage Net = NetworkManage(conf);
	Net.initialize();

	// Elevenlopp
	//ElevenLoop(obj);

}
