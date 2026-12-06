###############################################################################
#                            Target and Compiler                              #
###############################################################################
NAME_1 = WebServer

CFLAGS = -Wall -Wextra -Werror -std=c++98

CC = c++

PARAM:= ./config_files/standard.config

###############################################################################
#                                    Flags                                    #
###############################################################################
FLAGS = -Wall -Wextra -Werror -std=c++98

###############################################################################
#                                 Includes                                    #
###############################################################################
INC = -I ./

###############################################################################
#                              Builds' Directory                              #
###############################################################################
BUILD_DIR := build

###############################################################################
#                               Source Files                                  #
###############################################################################
SRC_FILES := 	./Network/NetworkManage.cpp \
				./Network/ListeningSocket/ListeningSocket.cpp \
				\
				./EventLoop/EventLoopSequential.cpp \
				./EventLoop/EventLoopPoll.cpp \
				./EventLoop/EventLoop.cpp \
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
				main.cpp

###############################################################################
#                               Object Files                                  #
###############################################################################
OBJ_FILES := $(SRC_FILES:./%.cpp=$(BUILD_DIR)/%.o)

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
	@$(CC) $(FLAGS) $(INC) -c $< -o $@

###############################################################################
#                               Build executable                              #
###############################################################################
$(NAME_1): $(OBJ_FILES)
	@$(CC) $(FLAGS) $(INC) $^ -o $@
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
	./$(NAME_1) $(PARAM)

###############################################################################
#                                 Sanitizer                                   #
###############################################################################
fsa: FLAGS += -fsanitize=address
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
