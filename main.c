#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>		//for fork, execvp
#include <sys/wait.h>	//for wait
#include <fcntl.h>



int main(){


	//main loop
	char* line = NULL;
	size_t len = 0 ; 
	while(1){
		char cwd[1024];
		getcwd(cwd, sizeof(cwd));
		printf("%s>", cwd);	//new command input signal

		ssize_t read_len=getline(&line, &len, stdin);	//signed return
		if(read_len==-1){
			break;
		}

		char* args[64];
		int argc=0;
		char* token=strtok(line, " \n"); 	//this is the token 
		while(token!=NULL){
			args[argc++]=token;
			token=strtok(NULL, " \n"); 
		}
		args[argc]=NULL;	//read the string and put tokens into args

		char* outfile=NULL;

		for(int i = 0 ; i < argc ; i++){
			if(strcmp(args[i], ">")==0){
				outfile=args[i+1];
				args[i]=NULL;
				argc=i;
				break;
			}
		}



		if (args[0]==NULL){
			continue;
		}

		if (strcmp(args[0], "exit")==0){
			break;
		}

		if(strcmp(args[0], "cd")==0){
			if(args[1]==NULL){
				chdir(getenv("HOME"));
			}
			else{
				if(chdir(args[1])!=0){
					perror("cd");
				}
			}
			continue;
		}


		pid_t pid = fork();
		if (pid==0){

			if(outfile!=NULL){
				int  fd = open(outfile, O_WRONLY | O_CREAT | O_TRUNC, 0644);
				if(fd<0){
					perror("open");
					exit(1);
				}
				dup2(fd, STDOUT_FILENO);
				close(fd);
			}

			execvp(args[0], args);
			perror("execvp");
			exit(1);
		}
		else if (pid>0){
			waitpid(pid, NULL, 0);
		}
		else{
			perror("fork");
		}



	}
	


	free(line);

	return 0; 
}