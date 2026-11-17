# Flags #

NAME = routing

CC = c++

CFLAGS = -Wall -Wextra -Werror -Wno-unused-variable -std=c++98 -g

# Files #

OBJS_DIR := objs

CPPFILES := main.cpp \
            Routing.cpp \
            HttpRequest.cpp \
            ParserUtils.cpp \
            HttpResponse.cpp

VPATH := .:..:../../HTTP:../../Responses

OBJS := $(addprefix $(OBJS_DIR)/, $(CPPFILES:.cpp=.o))
DEPS := $(OBJS:.o=.d)

OBJS = $(CPPFILES:%.cpp=$(OBJS_DIR)/%.o)

# Configuration #

all: $(OBJS_DIR) $(NAME)

$(OBJS_DIR):
	@mkdir -p $@
	@echo "Compiled objects."

$(OBJS_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -c $< -o $@

$(NAME): $(OBJS)
	@$(CC) $(CFLAGS) $(OBJS) -o $@
	@echo "Compiled $(NAME)"

# Phonies #

clean:
	@rm -rf $(OBJS_DIR)
	@echo "Cleaned object files"

fclean: clean
	@rm -rf $(NAME)
	@echo "Removed program"

re: fclean all
