/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ListeningSocket.cpp		                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
/*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include "ListeningSocket.hpp"

ListeningSocket::ListeningSocket(const Config& config)
    : fd(-1), config(config)
{}

void ListeningSocket::initialize()
{
    fd = socket(AF_INET, SOCK_STREAM, 0);

    if (fd == -1)
        throw std::runtime_error("Error creating socket");
}
