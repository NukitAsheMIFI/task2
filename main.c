#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <string.h>
#include <signal.h>
#define BUF_SIZE 256

typedef struct {
	char read_fname[BUF_SIZE];
	char write_fname[BUF_SIZE];
} ThreadArgs;

void* read_func(void *arg);
void* write_func(void *arg);
void clean_all(int, void *arg);

int main(int argc, char **argv){
	if (argc < 2){
		printf("вы не ввели название файла");
		return 1;
	}
	char *fifo_fname = argv[1];
	ThreadArgs args;
	memset(&args, 0, sizeof(ThreadArgs)); 
	
	if (mkfifo(fifo_fname, 0666) == 0) { 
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
	
	pthread_t threads[2]; //статическое выделение памяти, чтобы не было проблем с free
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
	return 0;
}

void *read_func(void *arg){
	ThreadArgs* args= (ThreadArgs*)arg;
	char *read_fname = args->read_fname;
	int f_read = open(read_fname, O_RDONLY);
	if (f_read == -1){
		perror("open for read error");
		clean_all(0, args);
		kill(getpid(), SIGKILL);
		return NULL;
	}
	ssize_t bytes_read;	
	char buf[BUF_SIZE];
	while ((bytes_read = read(f_read, buf, BUF_SIZE)) > 0){
		printf("Я получил сообщение: %s\n", buf);
		if (strcmp(buf, "пока") == 0){
			close(f_read);
			clean_all(0, args);
			kill(getpid(), SIGKILL);
		}
	}
	if (bytes_read == -1){
		perror("read error");
		close(f_read);
		clean_all(0, args);
		kill(getpid(), SIGKILL);
	}
	close(f_read);
	clean_all(0, args);
	kill(getpid(), SIGKILL);	
	return NULL;
}

void *write_func(void *arg){
	ThreadArgs* args = (ThreadArgs*)arg;
	char *write_fname = args->write_fname;
	int f_write = open(write_fname, O_WRONLY);
	if (f_write == -1){
		perror("open for write error");
		clean_all(0, args);
		kill(getpid(), SIGKILL);
		return NULL;
	}
	char buf[BUF_SIZE];
	while (1) {
		if (fgets(buf, BUF_SIZE, stdin) == NULL){
			close(f_write);
			clean_all(0, args);
			kill(getpid(), SIGKILL);
		}
		buf[strcspn(buf, "\n\r")] = '\0';
		if (write(f_write, buf, strlen(buf) + 1) == -1){
			perror("write_error");
			close(f_write);
			clean_all(0, args);
			kill(getpid(), SIGKILL);
		}
		
		if (strcmp(buf, "пока") == 0){
			close(f_write);
			clean_all(0, args);
			kill(getpid(), SIGKILL);
		}
	}
	return NULL;
}

void clean_all(int, void *arg){
	ThreadArgs *args = (ThreadArgs* )arg;
	unlink(args->read_fname);
	unlink(args->write_fname);
}
