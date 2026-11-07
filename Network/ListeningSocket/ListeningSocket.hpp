/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ListeningSocket.hpp		                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LISTENINGSOCKET_HPP
#define LISTENINGSOCKET_HPP

#include "ServerConfig.hpp"
#include <netinet/in.h>

class	ListeningSocket
{
	private:
		int		fd;
		Config	config;
		sockaddr_in addr;
		

	public:
		ListeningSocket();
		ListeningSocket(const Config& config);

		void printAddres();
		void initialize();
        int getFd() const;

};

#endif
