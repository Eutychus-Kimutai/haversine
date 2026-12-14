if [ "$1" = "build" ]; then
clang -std=c11 -Wall -Wextra -I. -Ibuild *.c parser/parser.c build/cJSON.c -lm -o main
elif [ "$1" = "run" ]; then 
	./main 
fi
