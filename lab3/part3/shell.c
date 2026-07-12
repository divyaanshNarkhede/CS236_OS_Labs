#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <strings.h>


#define MAX_INPUT_SIZE 1024
#define MAX_NUM_TOKENS 64

#define MAX_BG 64

pid_t bg_pids[MAX_BG];
int bg_count = 0;

/*
 * Splits the command string by space and returns the array of tokens
 * You'd need to free the memory after using these tokens.
 *
 * @param line: the input string
 * @return the array of tokens
 */
char** tokenize(char* line) {
    int token_no = 0;
    char** tokens = (char**)malloc(MAX_NUM_TOKENS * sizeof(char*));
    char* token = strtok(line, " \n\t");

    while (token != NULL && token_no < MAX_NUM_TOKENS) {
        tokens[token_no] = (char*)malloc(strlen(token) + 1);
        strcpy(tokens[token_no++], token);
        token = strtok(NULL, " \n\t");
    }
    tokens[token_no] = NULL;

    return tokens;
}

void handle_redirection(char** tokens) {
    for(int i=0;tokens[i]!=NULL;i++) {
         if(strcmp(tokens[i],"<")==0) {
            int fd=open(tokens[i+1],O_RDONLY);
            dup2(fd,STDIN_FILENO);
            close(fd);
            tokens[i]=NULL;
        }
        else if(strcmp(tokens[i],">")==0) {
            int fd=open(tokens[i+1],O_WRONLY|O_CREAT|O_TRUNC,S_IRWXU);
            dup2(fd,STDOUT_FILENO);
            close(fd);
            tokens[i]=NULL;
        }
        else if(strcmp(tokens[i],">>")==0) {
            int fd=open(tokens[i+1],O_WRONLY|O_CREAT|O_APPEND,S_IRWXU);
            dup2(fd,STDOUT_FILENO);
            close(fd);
            tokens[i]=NULL;
        }
    }
}

void execute_pipeline(char **tokens) {
    int fd[2],in=0;

    for(int i=0;tokens[i]!=NULL;i++) {
        if(strcmp(tokens[i],"|")==0) {
            tokens[i]=NULL;
            pipe(fd);

            pid_t pid=fork();

            if(pid==0) {

                signal(SIGINT, SIG_DFL);  
                signal(SIGTTOU, SIG_DFL);

                dup2(in,STDIN_FILENO);
                dup2(fd[1],STDOUT_FILENO);

                close(fd[0]);
                close(fd[1]);

                execvp(tokens[0],tokens);
                exit(0);
        
            }
            close(fd[1]);
            if (in != 0) close(in);
            in=fd[0];
            tokens=&tokens[i+1];
            i=-1;
        }
    }
    pid_t pid=fork();
    if(pid==0) {
        dup2(in,STDIN_FILENO);
        execvp(tokens[0],tokens);
        exit(0);

    }
    if(in!=0) close(in);

    while(wait(NULL)>0);
}

void reap_background() {
    int status;

    for(int i=0;i<bg_count;i++) {
        pid_t pid=waitpid(bg_pids[i],&status,WNOHANG);

        if(pid>0) {
            printf("Background process finished, pid: %d\n",pid);
            bg_pids[i]=bg_pids[bg_count-1];
            bg_count--;
            i--;
        }
    }
}


int main(int argc, char* argv[]) {

    signal(SIGINT,SIG_IGN);    ////
    signal(SIGTTIN, SIG_IGN);    ////
    signal(SIGTTOU, SIG_IGN);    ////

    char line[MAX_INPUT_SIZE];
    char** tokens;
    int i;

    while (1) {

        reap_background();

        bzero(line, sizeof(line));
        printf("$ ");
        char* ret = fgets(line, sizeof(line), stdin);
        if (ret == NULL) return 0;

        tokens = tokenize(line);

        if(!tokens[0]) {
            free(tokens);
            continue;
        }

        if(strcmp(tokens[0],"cd")==0) {
            chdir(tokens[1]);
            for(int i=0;tokens[i]!=NULL;i++) free(tokens[i]);
            free(tokens);
            continue;
        }

        for(int i=0;tokens[i]!=NULL;i++) {
            if(strcmp(tokens[i],"&")==0) {
                tokens[i]=NULL;
                pid_t pid=fork();
                if(pid==0) {
                    setpgid(0, 0);
                    signal(SIGINT, SIG_DFL);  
                    signal(SIGTTOU, SIG_DFL);

                    handle_redirection(tokens);
                    execvp(tokens[0],tokens);
                    perror("exec error");
                    exit(-1);
                }

                bg_pids[bg_count++]=pid;
                printf("Background process started, pid: %d\n",pid);
                for(int i=0;tokens[i]!=NULL;i++) free(tokens[i]);
                free(tokens);
                goto next;

            }
        }

        int has_pipe=0;
        for(int i=0;tokens[i]!=NULL;i++) {
            if(strcmp(tokens[i],"|")==0) {
                has_pipe=1;
                break;
            }
        }

        if(has_pipe) {
            execute_pipeline(tokens);
            for(int i=0;tokens[i]!=NULL;i++) free(tokens[i]);
            free(tokens);
            continue;
        }

        pid_t pid=fork();

        if(pid==0) {
            setpgid(0, 0);    ////
            signal(SIGINT, SIG_DFL);  
            signal(SIGTTOU, SIG_DFL);

            handle_redirection(tokens);
            execvp(tokens[0],tokens);
            perror("exec error");
            exit(-1);
        }
        else {
            tcsetpgrp(STDIN_FILENO, pid);   ////
            waitpid(pid,NULL,0);
            tcsetpgrp(STDIN_FILENO, getpgrp());    ////
        }
        for(int i=0;tokens[i]!=NULL;i++) free(tokens[i]);
        free(tokens);

        next: 
            continue;

    }


}
