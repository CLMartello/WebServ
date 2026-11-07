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

#include "configuration_tokenizer/includes/ServerConfig.hpp"
#include "./Network/ListeningSocket/ListeningSocket.hpp"
#include <vector>

class NetworkManage
{
	private:
		std::vector<ListeningSocket>	_listeningSockets;
		std::vector<ServerConfig>		_serverConfig;

	public:
		NetworkManage();
		NetworkManage(std::vector<ServerConfig> serverConfig);
		NetworkManage& operator=(const NetworkManage& other);
		~NetworkManage();
		
		void							initialize();
		std::vector<ListeningSocket>	getSockets();
};

#endif
