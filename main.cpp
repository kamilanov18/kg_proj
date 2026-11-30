#include <cstdio>
#include <cstdlib>
#include <exception>

#include "Game.h"

int main()
{
	try {
		Game game;
		game.Run();
		return EXIT_SUCCESS;
	} catch (const std::exception& e) {
		std::fprintf(stderr, "Fatal: %s\n", e.what());
		return EXIT_FAILURE;
	}
}
