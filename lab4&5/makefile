basic:
	g++ mastermind.cpp -o main -ldl -Wall -Wextra -DDYNAMIC
static:
	g++ mastermind.cpp decoder.cpp -o main -Wall -Wextra
dynamic:
	g++ decoder.cpp -o KMlib.so -shared -fPIC -Wall -Wextra
	g++ mastermind.cpp -o main -ldl -Wall -Wextra -DDYNAMIC
