#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
	printf("[MROWKA] Rozpoczeto prace. PID %d\n", (int)getpid());
	sleep(3);
	printf("[MROWKA] Zakonczono prace. PID %d\n", (int)getpid());

	return EXIT_SUCCESS;
}
