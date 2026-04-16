##
## EPITECH PROJECT, 2022
## makefile
## File description:
## makefile
##

NAME	=	game

all:	$(NAME)

$(NAME):
	make -C nibbler
	make -C Pacman
	make -C breakout
	make -C spaceinvaders
	make -C tetris

clean:
	make clean -C nibbler
	make clean -C Pacman
	make clean -C breakout
	make clean -C spaceinvaders
	make clean -C tetris

fclean: clean
	make fclean -C nibbler
	make fclean -C Pacman
	make fclean -C breakout
	make fclean -C spaceinvaders
	make fclean -C tetris

re:	fclean all