#* ************************************************************************** */
#*                                                                            */
#*                                                        :::      ::::::::   */
#*   Makefile		                                    :+:      :+:    :+:   */
#*                                                    +:+ +:+         +:+     */
#*   By: frnicola <marvin@42.fr>                    +#+  +:+       +#+        */
#*                                                +#+#+#+#+#+   +#+           */
#*   Created: 2026/10/31 17:44:00 by frnicola          #+#    #+#             */
#*   Updated: 2026/10/31 17:44:03 by frnicola         ###   ########.fr       */
#*                                                                            */
#* ************************************************************************** */

NAME_1 = EventLoop

CFLAGS = -Wall -Wextra -Werror -std=c++98

CC = c++

INC = -I ./

# ======= Vars =======

obj_dir = build/

src = EventLoop.cpp

tmp = $(notdir $(src))
obj = $(tmp:.cpp=.o)

# ======= Rules =======

all: $(NAME_1)

# ======= Link Rule =======

$(NAME_1): $(addprefix $(obj_dir), $(obj))
	$(CC) $(CFLAGS) $^ -o $@

build/%.o : %.cpp | $(obj_dir)
	$(CC) $(CFLAGS) $(INC) -c $< -o $@

# ==============================

$(obj_dir):
	mkdir -p $@

clean:
	rm -rf $(obj_dir)

fclean: clean
	rm -f $(NAME_1)

re: fclean all

fsa: CFLAGS += -fsanitize=address
fsa: re

.PHONY: all clean fclean re fsa
