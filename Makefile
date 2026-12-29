###############################################################################
#                            Target and Compiler                              #
###############################################################################
NAME_1 = WebServer

CFLAGS = -Wall -Wextra -Werror -std=c++98

# -MMD -MP write a .d file per object listing the headers it includes,
# so changing a .hpp rebuilds every .cpp that uses it.
DEPFLAGS = -MMD -MP

CC = c++

INC = -I ./

PARAM = config_files/standard.config

###############################################################################
#                              Builds' Directory                              #
###############################################################################
BUILD_DIR := build

###############################################################################
#                               Source Files                                  #
###############################################################################
SRC_FILES := 	./Network/NetworkManage.cpp \
				./Network/NetworkManageInit.cpp \
				./Network/ListeningSocket/ListeningSocket.cpp \
				./Network/ListeningSocket/SocketAddress.cpp \
				./Network/ListeningSocket/ListeningSocketHosts.cpp \
				\
				./EventLoop/ClientRequest.cpp \
				./EventLoop/ClientRequestHost.cpp \
				./EventLoop/EventLoop.cpp \
				./EventLoop/EventLoopPoll.cpp \
				./EventLoop/EventLoopIO.cpp \
				./EventLoop/EventLoopSend.cpp \
				./EventLoop/EventLoopFds.cpp \
				./EventLoop/EventLoopCgi.cpp \
				./EventLoop/EventLoopTimeout.cpp \
				./Routing/Routing.cpp \
				./Routing/RoutingCgi.cpp \
				./Routing/RoutingPath.cpp \
				./Responses/HttpResponse.cpp \
				./Responses/HttpResponseCgi.cpp \
				./Responses/HttpResponseRedirect.cpp \
				\
				./Server_Configuration/src/Configuration.cpp \
				./Server_Configuration/src/LocationConfig.cpp \
				./Server_Configuration/src/ParserConfig.cpp \
				./Server_Configuration/src/ServerConfig.cpp \
				./Server_Configuration/src/Token.cpp \
				\
				./HTTP/Parser.cpp \
				./HTTP/HttpRequest.cpp \
				./HTTP/ParserUtils.cpp \
				\
				./FileSystem/FileSystem.cpp \
				./FileSystem/FileSysInterface.cpp \
				\
				./Cgi/Cgi.cpp \
				./Cgi/CgiPipeEnd.cpp \
				main.cpp

OBJ_FILES := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(patsubst ./%,%,$(SRC_FILES)))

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
		

###############################################################################
#                                Basic Rules                                  #
###############################################################################
.PHONY: all clean fclean re run fsa

all: $(BUILD_DIR) $(NAME_1)

###############################################################################
#                               Create ./build                                #
###############################################################################
$(BUILD_DIR):
	@mkdir -p $@
	@echo "$(GREEN)Creating$(RESET) $(BUILD_DIR)"
	@echo "$(GREEN)Compiling objects$(RESET)"

###############################################################################
#                        Compile objects into /build                          #
###############################################################################
$(BUILD_DIR)/%.o: %.cpp
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) $(DEPFLAGS) $(INC) -c $< -o $@

-include $(OBJ_FILES:.o=.d)

###############################################################################
#                               Build executable                              #
###############################################################################
$(NAME_1): $(OBJ_FILES)
	@$(CC) $(CFLAGS) $(INC) $^ -o $@
	@echo "$(YELLOW)Compiled$(RESET) $(NAME_1)"

###############################################################################
#                       Run with Standard Config                              #
###############################################################################
run: $(NAME_1) $(PARAM)
	@echo "$(YELLOW)Running with $(RESET)$(PARAM)"
	@./$(NAME_1) $(PARAM)

###############################################################################
#                                  Valgrind                                   #
###############################################################################
valgrind: $(NAME_1) $(PARAM)
	@echo "$(YELLOW)Running on Valgrind$(RESET)"
	@valgrind --leak-check=full \
	--show-leak-kinds=all \
	--track-fds=yes \
	./$(NAME_1) $(PARAM)

###############################################################################
#                                 Sanitizer                                   #
###############################################################################
fsa: CFLAGS += -fsanitize=address
fsa: re

###############################################################################
#                                  Clean up                                   #
###############################################################################
clean:
	@rm -rf $(BUILD_DIR)
	@echo "$(BLUE)Cleaned object files$(RESET)"

fclean: clean
	@rm -f $(NAME_1)
	@echo "$(BLUE)Cleaned executables$(RESET) $(NAME_1)"

re: fclean all

###############################################################################
#                               Color Codes                                   #
###############################################################################
RED = \033[1;31m

GREEN = \033[1;32m

YELLOW = \033[1;33m

BLUE = \033[1;34m

RESET = \033[0m
