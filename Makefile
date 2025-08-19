# Название исполняемого файла
NAME = cube

# Компилятор и флаги
CC = gcc
# CFLAGS = -Wall -Wextra -Werror

# Пути к MiniLibX и её файлам
MLX_DIR = minilibx_macos
MLX_LIB = $(MLX_DIR)/libmlx.a
MLX_INC = $(MLX_DIR)

# Путь к вашим файлам
SRC = main.c
OBJ = $(SRC:.c=.o)

# Фреймворки для macOS
FRAMEWORKS = -framework OpenGL -framework AppKit

# Правило для сборки исполняемого файла
$(NAME): $(OBJ)
	$(MAKE) -C $(MLX_DIR) # Сборка MiniLibX
	$(CC) $(OBJ) -L$(MLX_DIR) -lmlx $(FRAMEWORKS) -o $(NAME)

# Компиляция объектных файлов
%.o: %.c
	$(CC) -I$(MLX_INC) -c $< -o $@

# Очистка объектных файлов
clean:
	rm -f $(OBJ)
	$(MAKE) -C $(MLX_DIR) clean

# Полная очистка
fclean: clean
	rm -f $(NAME)

# Пересборка проекта
re: fclean $(NAME)

# Фиктивные правила
.PHONY: all clean fclean re
