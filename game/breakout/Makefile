##
## Arcade Project
## game/breakout/Makefile
##

SRC	=	breakout.cpp				\
		../../Object/AObject.cpp	\
		../../src/AErr.cpp

OBJ	=	breakout.o				\
		AObject.o				\
		AErr.o

NAME	=	arcade_breakout.so

all:	$(NAME)

$(NAME):
	g++ -c -fPIC $(SRC) -std=c++20 -W -Wall -Wextra -Werror -fno-gnu-unique
	g++ -shared -fPIC $(OBJ) -o $(NAME) -std=c++20 -W -Wall -Wextra -Werror -fno-gnu-unique
	cp $(NAME) ../../lib

clean:
	rm -f *.o

fclean: clean
	rm -f $(NAME)
	rm -f ../../lib/$(NAME)

re:	fclean all
