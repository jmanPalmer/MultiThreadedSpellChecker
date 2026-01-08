Val: Checker.c Checker.h
	gcc Checker.c -o checker -lm
	valgrind --leak-check=full --verbose ./checker 

Check: Checker.c Checker.h
	gcc Checker.c -o checker -lm
