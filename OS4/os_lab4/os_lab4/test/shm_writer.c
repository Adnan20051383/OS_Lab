#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/stat.h>

int main (int argc, char *argv[]) {

	int segment_id;
	char *shared_memory;
	int shared_segment_size = 1000;
	
	segment_id = shmget(0x1234, shared_segment_size, IPC_CREAT | S_IRUSR | S_IWUSR);
	shared_memory = (char*) shmat(segment_id, NULL, 0);
	printf("shared mem attached at address %p \n", shared_memory);
	sprintf(shared_memory, "%s", argv[1]);
	shmdt(shared_memory);
	return 0;
}
