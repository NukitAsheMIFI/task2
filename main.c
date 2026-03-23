#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#define BUF_SIZE 256

typedef struct {
	char filename[BUF_SIZE]; 
	int error_code; 
	pid_t sender_pid; //pid отправителя
	char text[BUF_SIZE]; //массив, а не указатель, потому что в другом процессе адрес будет указывать в никуда 
} ThreadArgs;

void* file_read(void *arg);
void* file_write(void *arg);

int main(int argc, char **argv){
	if (argc < 2){
		printf("вы не ввели название файла");
		return 1;
	}
	char *filename = argv[1];
	ThreadArgs fifo;
	memset(&fifo, 0, sizeof(ThreadArgs)); //обнуление структуры
	strcpy(fifo.filename, filename);
	fifo.error_code = 0;
	if (mkfifo(filename, 0666) == -1) { //чтение и запись разрешены всем
		if (errno != EEXIST) {
			perror("mkfifo error");
			exit(EXIT_FAILURE);
		}
	}
	pthread_t *threads = malloc(2 * sizeof(pthread_t));
	int res = pthread_create(&threads[0], NULL, file_read, &fifo);
	if (res!=0){
		perror("pthread_create error");
		return 1;
	}
	res = pthread_create(&threads[1], NULL, file_write, &fifo);
	if (res!=0) {
		printf("pthread_create error\n");
		return 1;
	}
	for (int i = 0; i < 2; i++) {
		pthread_join(threads[i], NULL);
	}
	unlink(filename);
	return 0;
}

void *file_read(void *arg){
	ThreadArgs* fifo= (ThreadArgs*)arg;
	char *filename = fifo->filename;
	int f_read = open(filename, O_RDONLY);
	if (f_read == -1){
		perror("open error");
		fifo->error_code = 1;
		return NULL;
	}
	ThreadArgs incoming;
	ssize_t bytes_read;	
	while ((bytes_read = read(f_read, &incoming, sizeof(ThreadArgs))) > 0){
		if (bytes_read == -1){
			perror("read error");
			close(f_read);
			fifo->error_code = 1;
			break;
		}
		if (incoming.sender_pid == getpid()){
			printf("Здесь\n");
			continue;
		}
		
		printf("Я получил сообщение: %s\n", incoming.text);
		if (strcmp(incoming.text, "пока") == 0){
			break;
		}
	}	
	close(f_read);
	return NULL;
}

void *file_write(void *arg){
	ThreadArgs* fifo = (ThreadArgs*)arg;
	char *filename = fifo->filename;
	int f_write = open(filename, O_WRONLY);
	if (f_write == -1){
		perror("open error");
		fifo->error_code = 1;
		return NULL;
	}
	char buf[BUF_SIZE];
	fifo->sender_pid = getpid();
	while (1) {
		fgets(buf, BUF_SIZE, stdin);
		buf[strcspn(buf, "\n")] = '\0';
		strcpy(fifo->text,buf);
		if (write(f_write, fifo, sizeof(ThreadArgs)) == -1){
			perror("write_error");
			close(f_write);
			fifo->error_code = 1;
			break;
		}
		
		if (strcmp(buf, "пока") == 0){
			break;
		}
	}
	close(f_write);
	return NULL;
}


