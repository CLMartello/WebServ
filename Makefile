NAME_1 = WebServer

CFLAGS = -Wall -Wextra -Werror -std=c++98

CC = c++

INC = -I ./

# ======= Vars =======

obj_dir = build/

src = ./Network/NetworkManage.cpp \
		./Network/ListeningSocket/ListeningSocket.cpp \
		\
		./EventLoop/ClientRequest.cpp \
		./EventLoop/EventLoopPoll.cpp \
		./EventLoop/EventLoop.cpp \
		\
		./configuration_tokenizer/src/LocationConfig.cpp \
		./configuration_tokenizer/src/ServerConfig.cpp \
		\
		./Routing/Routing.cpp \
		./Responses/HttpResponse.cpp \
		./HTTP/Parser.cpp \
		./HTTP/HttpRequest.cpp \
		./HTTP/ParserUtils.cpp \
		\
		main.cpp 
		

obj = $(src:./%.cpp=$(obj_dir)%.o)

# ======= Rules =======

all: $(NAME_1)

# ======= Link Rule =======

$(NAME_1): $(obj)
	$(CC) $(CFLAGS) $(INC) $^ -o $@

$(obj_dir)%.o : %.cpp
	mkdir -p $(@D)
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
