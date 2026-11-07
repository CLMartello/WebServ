/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   NetworkManage.hpp                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef NETWORCKMANAGE_HPP
#define NETWORCKMANAGE_HPP

#include "ServerConfig.hpp"
#include "./Network/ListeningSocket/ListeningSocket.hpp"
#include <vector>

class NetworkManage
{
	private:
		std::vector<ListeningSocket>	listeningSockets;
		ServerConfig	serverConfig;

	public:
		NetworkManage();
		NetworkManage(ServerConfig serverConfig);
		
		void	initialize();
		ListeningSocket getSocket(int pos);
};

#endif
