
SRCS =  config.cpp configparser.cpp location.cpp main.cpp request.cpp\
		response.cpp serverconfig.cpp server.cpp utils/utils.cpp utils/utils_webserv.cpp methods/cgi.cpp \
		methods/delete.cpp methods/get.cpp methods/post.cpp webserv.cpp client/client.cpp client/client_parsing_request_line.cpp  \
		client/client_parsing_headers.cpp client/client_parsing_body.cpp

SRCS := $(addprefix src/, $(SRCS))
INCLUDES = "./inc"

OBJS = $(SRCS:.cpp=.o)

NAME = webserv

CXX = c++

CXXFLAGS = -Wall -Wextra -Werror -std=c++98 -g -O0 -I$(INCLUDES)

RM = rm -f

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(RM) $(OBJS)

fclean: clean
	$(RM) $(NAME)

re: fclean all

run: all clean #compiles the code, then removes object files, then starts the server with default configuration
	./$(NAME) default.conf