#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>		//for fork, execvp
#include <sys/wait.h>	//for wait
#include <fcntl.h>

//copies a block of memory size of len, from start onwards (doesn't have \0)
//const for read only in this function, do not modify. More useful for pointers, other stuff is copied by value
static char *dup_range(const char *start, size_t len) {
	char *copy = malloc(len + 1);
	if (copy == NULL) {
		perror("malloc");
		exit(1);
	}
	memcpy(copy, start, len);
	copy[len] = '\0';
	return copy;
}

//needed if we have something with \0 at the end
static char *dup_string(const char *s) {
	return dup_range(s, strlen(s));
}

static int tokenize(const char *line, char **tokens, int max_tokens) {
	const char *p = line;
	int count = 0;

	while (*p != '\0') {
		while (*p == ' ' || *p == '\t' || *p == '\n') {
			p++;
		}

		if (*p == '\0') {
			break;
		}

		if (*p == '"') {
			p++;
			const char *start = p;
			while (*p != '\0' && *p != '"') {
				p++;
			}
			tokens[count++] = dup_range(start, (size_t)(p - start));
			if (count >= max_tokens) {
				break;
			}
			if (*p == '"') {
				p++;
			}
			continue;
		}

		if (*p == '>' || *p == '<') {
			if (*p == '>' && *(p + 1) == '>') {
				tokens[count++] = dup_string(">>");
				p += 2;
			}
			else {
				tokens[count++] = dup_string(*p == '>' ? ">" : "<");
				p++;
			}
			if (count >= max_tokens) {
				break;
			}
			continue;
		}

		const char *start = p;
		while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\n' && *p != '"' && *p != '>' && *p != '<') {
			p++;
		}
		tokens[count++] = dup_range(start, (size_t)(p - start));
		if (count >= max_tokens) {
			break;
		}
	}

	tokens[count] = NULL;
	return count;
}

int main(void) {

	//main loop
	char* line = NULL;
	size_t len = 0 ; 
	int should_exit = 0;
	while(1){
		char cwd[1024];
		getcwd(cwd, sizeof(cwd));
		printf("%s>", cwd);	//new command input signal

		ssize_t read_len=getline(&line, &len, stdin);	//signed return
		if(read_len==-1){
			if(feof(stdin)){
				break;
			}
			perror("getline");
			break;
		}

		char* tokens[64];
		char* args[64];
		int argc=0;
		int token_count = tokenize(line, tokens, 64);

		char* infile=NULL;
		char* outfile=NULL;
		int append=0;

		for(int i = 0 ; i < token_count ; i++){
			char* token = tokens[i];
			if(strcmp(token, ">")==0){
				if(i + 1 >= token_count){
					fprintf(stderr, "syntax error: missing filename after >\n");
					goto cleanup;
				}
				outfile = tokens[++i];
			}
			else if(strcmp(token, ">>")==0){
				if(i + 1 >= token_count){
					fprintf(stderr, "syntax error: missing filename after >>\n");
					goto cleanup;
				}
				outfile = tokens[++i];
				append = 1;
			}
			else if(strcmp(token, "<")==0){
				if(i + 1 >= token_count){
					fprintf(stderr, "syntax error: missing filename after <\n");
					goto cleanup;
				}
				infile = tokens[++i];
			}
			else{
				args[argc++] = token;
			}
		}
		args[argc]=NULL;

		if (args[0]==NULL){
			goto cleanup;
		}

		if (strcmp(args[0], "exit")==0){
			should_exit = 1;
			goto cleanup;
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
			goto cleanup;
		}

		pid_t pid = fork();
		if (pid==0){
			if(infile!=NULL){
				int fd = open(infile, O_RDONLY);
				if(fd<0){
					perror("open");
					exit(1);
				}
				dup2(fd, STDIN_FILENO);
				close(fd);
			}

			if(outfile!=NULL){
				int flags = O_WRONLY | O_CREAT | O_TRUNC;
				if(append){
					flags = O_WRONLY | O_CREAT | O_APPEND;
				}
				int fd = open(outfile, flags, 0644);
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

	cleanup:
		for(int i = 0 ; i < token_count ; i++){
			free(tokens[i]);
		}
		if (should_exit){
			break;
		}
	}
	
	free(line);

	return 0; 
}