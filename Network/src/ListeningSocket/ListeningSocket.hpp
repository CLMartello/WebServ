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

#include <iostream>
#include <string>
#include "ServerConfig.hpp"

class	ListeningSocket
{
	private:
		int		fd;
		Config	config;
	
	public:
		ListeningSocket(const Config& config);

		void initialize();
        int getFd() const;

};



