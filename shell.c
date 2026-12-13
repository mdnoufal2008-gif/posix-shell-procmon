#define _POSIX_C_SOURCE 200809L
#include<errno.h>
#include<fcntl.h>
#include<signal.h>
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<sys/types.h>
#include<sys/wait.h>
#include<unistd.h>

#define MAX_L 1024
#define MAX_A 64

void reap(int s){
    (void)s;
    int e=errno;
    while(waitpid(-1,NULL,WNOHANG)>0){}
    errno=e;
}

void procmon(char *pid){
    char path[256],buf[256];
    snprintf(path,sizeof(path),"/proc/%s/status",pid);
    FILE *fp=fopen(path,"r");
    if(!fp){
        perror("procmon");
        return;
    }
    while(fgets(buf,sizeof(buf),fp)){
        if(!strncmp(buf,"Name:",5)||!strncmp(buf,"State:",6)||
           !strncmp(buf,"Pid:",4)||!strncmp(buf,"PPid:",5)||
           !strncmp(buf,"VmRSS:",6)||!strncmp(buf,"Threads:",8)){
            printf("%s",buf);
        }
    }
    fclose(fp);
}

int parse(char *cmd,char **argv,char **in,char **out){
    int c=0;
    *in=NULL;
    *out=NULL;
    char *t=strtok(cmd," \t\r\n");
    while(t&&c<MAX_A-1){
        if(!strcmp(t,"<")){
            *in=strtok(NULL," \t\r\n");
        }else if(!strcmp(t,">")){
            *out=strtok(NULL," \t\r\n");
        }else{
            argv[c++]=t;
        }
        t=strtok(NULL," \t\r\n");
    }
    argv[c]=NULL;
    return c;
}

void run_pipe(char *l,char *r){
    int fd[2];
    if(pipe(fd)<0){
        perror("pipe");
        return;
    }
    pid_t p1=fork();
    if(p1==0){
        signal(SIGINT,SIG_DFL);
        dup2(fd[1],1);
        close(fd[0]);
        close(fd[1]);
        char *argv[MAX_A],*in,*out;
        parse(l,argv,&in,&out);
        if(argv[0])execvp(argv[0],argv);
        perror("execvp");
        _exit(127);
    }
    pid_t p2=fork();
    if(p2==0){
        signal(SIGINT,SIG_DFL);
        dup2(fd[0],0);
        close(fd[0]);
        close(fd[1]);
        char *argv[MAX_A],*in,*out;
        parse(r,argv,&in,&out);
        if(argv[0])execvp(argv[0],argv);
        perror("execvp");
        _exit(127);
    }
    close(fd[0]);
    close(fd[1]);
    waitpid(p1,NULL,0);
    waitpid(p2,NULL,0);
}

int main(void){
    struct sigaction sa;
    memset(&sa,0,sizeof(sa));
    sa.sa_handler=reap;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags=SA_RESTART|SA_NOCLDSTOP;
    sigaction(SIGCHLD,&sa,NULL);
    signal(SIGINT,SIG_IGN);

    char line[MAX_L];
    while(1){
        printf("nsh> ");
        fflush(stdout);
        if(!fgets(line,sizeof(line),stdin)){
            printf("\n");
            break;
        }

        char *p=strchr(line,'|');
        if(p){
            *p='\0';
            run_pipe(line,p+1);
            continue;
        }

        char *argv[MAX_A],*in,*out;
        int c=parse(line,argv,&in,&out);
        if(c==0)continue;

        int bg=0;
        if(!strcmp(argv[c-1],"&")){
            bg=1;
            argv[--c]=NULL;
        }

        if(!strcmp(argv[0],"exit"))break;
        if(!strcmp(argv[0],"cd")){
            char *d=argv[1]?argv[1]:getenv("HOME");
            if(d&&chdir(d)!=0)perror("cd");
            continue;
        }
        if(!strcmp(argv[0],"procmon")){
            if(!argv[1])fprintf(stderr,"Usage: procmon <pid>\n");
            else procmon(argv[1]);
            continue;
        }

        pid_t pid=fork();
        if(pid<0){
            perror("fork");
        }else if(pid==0){
            signal(SIGINT,SIG_DFL);
            if(in){
                int f1=open(in,O_RDONLY);
                if(f1<0){perror("open");_exit(1);}
                dup2(f1,0);
                close(f1);
            }
            if(out){
                int f2=open(out,O_WRONLY|O_CREAT|O_TRUNC,0644);
                if(f2<0){perror("open");_exit(1);}
                dup2(f2,1);
                close(f2);
            }
            execvp(argv[0],argv);
            perror("execvp");
            _exit(127);
        }else{
            if(bg)printf("[bg %d]\n",pid);
            else waitpid(pid,NULL,0);
        }
    }
    return 0;
}
