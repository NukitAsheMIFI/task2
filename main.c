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
	char read_fname[BUF_SIZE];
	char write_fname[BUF_SIZE];
	int error_code;  
} ThreadArgs;

void* read_func(void *arg);
void* write_func(void *arg);

int main(int argc, char **argv){
	if (argc < 2){
		printf("вы не ввели название файла");
		return 1;
	}
	char *fifo_fname = argv[1];
	ThreadArgs args;
	memset(&args, 0, sizeof(ThreadArgs)); //обнуление структуры
	
	if (mkfifo(fifo_fname, 0666) == 0) { //чтение и запись разрешены всем
		strcpy(args.write_fname, fifo_fname);
		sprintf(args.read_fname, "%s_copy", fifo_fname);
		if (mkfifo(args.read_fname, 0666) == -1 && errno != EEXIST) {
			perror("mkfifo error");
			return 1;
		}
	} else if (errno == EEXIST){
		strcpy(args.read_fname, fifo_fname);
		sprintf(args.write_fname, "%s_copy", fifo_fname);
		if (mkfifo(args.write_fname, 0666) == -1 && errno != EEXIST) {
			perror("mkfifo error");
			return 1;
		}
	} else {
		perror("mkfifo error");
		return 1;
	}
	
	pthread_t *threads = malloc(2 * sizeof(pthread_t));
	int res = pthread_create(&threads[0], NULL, read_func, &args);
	if (res!=0){
		perror("pthread_create error");
		return 1;
	}
	res = pthread_create(&threads[1], NULL, write_func, &args);
	if (res!=0) {
		printf("pthread_create error\n");
		return 1;
	}
	for (int i = 0; i < 2; i++) {
		pthread_join(threads[i], NULL);
	}
	unlink(args.write_fname);
	unlink(args.read_fname);
	free(threads);
	return 0;
}

void *read_func(void *arg){
	ThreadArgs* args= (ThreadArgs*)arg;
	char *read_fname = args->read_fname;
	int f_read = open(read_fname, O_RDONLY);
	if (f_read == -1){
		perror("open for read error");
		args->error_code = 1;
		return NULL;
	}
	ssize_t bytes_read;	
	char buf[BUF_SIZE];
	while ((bytes_read = read(f_read, buf, BUF_SIZE)) > 0){
		if (bytes_read == -1){
			perror("read error");
			close(f_read);
			args->error_code = 1;
			break;
		}
		
		printf("Я получил сообщение: %s\n", buf);
		if (strcmp(buf, "пока") == 0){
			break;
		}
	}	
	close(f_read);
	return NULL;
}

void *write_func(void *arg){
	ThreadArgs* args = (ThreadArgs*)arg;
	char *write_fname = args->write_fname;
	int f_write = open(write_fname, O_WRONLY);
	if (f_write == -1){
		perror("open for write error");
		args->error_code = 1;
		return NULL;
	}
	char buf[BUF_SIZE];
	while (1) {
		fgets(buf, BUF_SIZE, stdin);
		buf[strcspn(buf, "\n")] = '\0';
		if (write(f_write, buf, strlen(buf) + 1) == -1){
			perror("write_error");
			close(f_write);
			args->error_code = 1;
			break;
		}
		
		if (strcmp(buf, "пока") == 0){
			break;
		}
	}
	close(f_write);
	return NULL;
}


