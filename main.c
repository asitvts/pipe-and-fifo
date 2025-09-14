#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>


/*🔧 Question: Interprocess Communication Using Pipe and FIFO

Write a C program that creates two child processes:

Child Process A will generate a sequence of integers from 1 to N (where N is provided as a command-line argument), and send them via an unnamed pipe (pipe) to the parent process.
The Parent Process will receive the numbers from the unnamed pipe, check whether they are even, and forward only the even numbers to a named pipe (FIFO).
Child Process B will read from the named pipe (FIFO) and write the even numbers to a file called even_numbers.txt.

🔗 Requirements:

Use an unnamed pipe for communication between Child A and the Parent.
Use a named FIFO for communication between the Parent and Child B.
Properly handle creation and deletion of the FIFO file.
Implement error handling for all system calls.*/

#define PATH "myfif"


int main(int argc, char** argv){

	unlink(PATH);

	if(mkfifo(PATH,0660)==-1){
		if(errno==EEXIST){
			printf("fifo already exists\n");
		}
		else{
			perror("error :\n");
			return 1;
		}
	}
	
	int fif_des = open(PATH, O_RDWR);
	if(fif_des==-1){
		printf("error opening fifo\n");
		return 2;
	}
	
	printf("fifo opened\n");
	
	
	int fd[2];
	
	if(pipe(fd)==-1){
		printf("some kind of error while creating the pipe\n");
		return 3;
	}
	
	printf("pipe created\n");

	int id = fork();
	if(id==-1){
		printf("fork failed\n");
		return 4;
	}
	
	
	
	else if(id==0){		// child A
	
		close(fd[0]);		// close the read end
	
		int n=atoi(argv[1]);
		
		for(int i=1; i<=n; i++){
			int num=i;
			
			int bytes_sent=write(fd[1],&num,sizeof(num));
			if(bytes_sent==-1){
				printf("some error while sending i\ncontinuing\n");
			}
		}
		
		int num=-1;
		write(fd[1],&num,sizeof(num));
		
		close(fd[1]);		// close the write end
		
	}
	
	
	else {		// parent process
	
		close(fd[1]);		// close the write end
		
		
		int id2 = fork();
		if(id2==-1){
			printf("second fork failed\n");
			close(fd[0]);
			unlink(PATH);
			return 5;
		}
		
		else if(id2==0){		// child B
		
			close(fd[0]);
			close(fd[1]);
			
			FILE* fptr = NULL;
			fptr= fopen("numbers.txt", "w");
			if(fptr==NULL){
				printf("error opening file\n");
				return 6;
			}
			
			printf("file opened\n");
			
			while(1){
				
				int num;
				
				int bytes_read = read(fif_des, &num, sizeof(num));
				if(bytes_read < 0){
					printf("error receiving data\ncontinuing\n");
				}
				else if(bytes_read==0){
					printf("parent closed\n");
					unlink(PATH);
					return 7;
				}
				
				
				if(num==-1){
					fclose(fptr);
					break;
				}
				
				fprintf(fptr, "%d\n", num);
			
			}
		
		
		}
		else{
			while(1){
			
				int num;
				
				int bytes_read=read(fd[0], &num, sizeof(num));
				
				if(bytes_read < 0){
					printf("error receiving data\ncontinuing\n");
				}
				else if(bytes_read==0){
					printf("child A closed\n");
					close(fd[0]);
					unlink(PATH);
					return 8;
				}
				

				if(num==-1){
					int bytes_sent=write(fif_des, &num, sizeof(num));
					if(bytes_sent==-1){
						printf("error sending %d\n",num);
					}
					break;
				}
				
				if(num%2==0){		// even number
					int bytes_sent=write(fif_des, &num, sizeof(num));
					if(bytes_sent==-1){
						printf("error sending %d\n",num);
					}
				}
				
			
			}
		}
	}
	
	wait(NULL);
	wait(NULL);
		
	unlink(PATH);

	return 0;
}




