#include "shell.h"
#include "global.h"
#include "stdint.h"
#include "string.h"
#include "syscall.h"
#include "stdio.h"
#include "../fs/file.h"
#include "../kernel/debug.h"
#include "buildin_cmd.h"
#include "../fs/fs.h"
#include "../userprog/exec.h"

#define cmd_len    128 //最大支持128个字符
#define MAX_ARG_NR 16  //命令名外支持15个参数

char cmd_line[cmd_len] = {0};
char cwd_cache[MAX_PATH_LEN] = {0}; //目录的缓存 执行cd则移动到其他目录去
char final_path[MAX_PATH_LEN];
char* argv[MAX_ARG_NR];   //参数

//固定输出提示
void print_prompt(void)
{
    printf("[zjr 6@localhost %s]$ ",cwd_cache);
}

/* 从键盘缓冲区中最多读入 count 个字节到 buf */
void readline(char* buf, int32_t count) {
    ASSERT(buf != NULL && count > 0);

    char* pos = buf;
    while(read(stdin_no, pos, 1) != -1 && (pos - buf) < count) {
        // 在不出错情况下, 直到找到回车符才返回
        switch(*pos) {
            // 找到回车或换行符后认为键入的命令结束, 直接返回
            case '\n':
            case '\r':
                *pos = 0;           // 添加 cmd_line 的终止字符 0
                putchar('\n');
                return;

            case '\b':
                // 阻止删除非本次输入的信息
                if(buf[0] != '\b') {
                    --pos;          // 退回到缓冲区 cmd_line 中上一个字符
                    putchar('\b');
                }
                break;

            // ctrl + l 清屏
            case 'l' - 'a':
                // 1. 先将当前的字符 'l'-'a' 置为 0
                *pos = 0;
                // 2. 再将屏幕清空
                clear();
                // 3. 打印提示符
                print_prompt();
                // 4. 将之前键入的内容再次打印
                printf("%s", buf);
                break;

            // ctrl + u 清掉输入
            case 'u' - 'a':
                while(buf != pos) {
                    // 连续退格
                    putchar('\b');
                    *(pos--) = 0;
                }
                break;

            default:
                // 非控制键则输出字符
                putchar(*pos);
                pos++;
        }
    }

    printf("readline: can`t find enter_key in the cmd_line, max num of char is 128\n");
}


/* 分析字符串 cmd_str 中以 token 为分隔符的单词, 将各单词的指针存入 argv 数组 */
int32_t cmd_parse(char* cmd_str, char** argv, char token) {
    ASSERT(cmd_str != NULL);
    int32_t arg_idx = 0;

    while(arg_idx < MAX_ARG_NR) {
        argv[arg_idx] = NULL;
        arg_idx++;
    }
    char* next = cmd_str;
    int32_t argc = 0;

    // 外层循环处理整个命令行
    while(*next) {
        // 去除命令字或参数之间的空格
        while(*next == token) {
            next++;
        }

        // 处理最后一个参数后接空格的情况, 如 "ls dir2 "
        if(*next == 0) {
            break;
        }

        argv[argc] = next;

        // 内层循环处理命令行中的每个命令字及参数
        while(*next && *next != token) {
            // 在字符串结束前找单词分隔符
            next++;
        }

        // 如果未结束(是token字符), 使 tocken 变成 0
        if(*next) {
            // 将 token 字符替换为字符串结束符 0, 做为一个单词的结束, 并将字符指针 next 指向下一个字符
            *next++ = 0;
        }

        // 避免 argv 数组访问越界, 参数过多则返回 0
        if(argc > MAX_ARG_NR) {
            return -1;
        }

        argc++;
    }

    return argc;
}

/* 执行命令 */
static void cmd_execute(uint32_t argc, char** argv) {
    if (!strcmp("ls", argv[0])) {
        buildin_ls(argc, argv);

    } else if (!strcmp("cd", argv[0])) {
        if (buildin_cd(argc, argv) != NULL) {
			memset(cwd_cache, 0, MAX_PATH_LEN);
			strcpy(cwd_cache, final_path);
		}

    } else if (!strcmp("pwd", argv[0])) {
		buildin_pwd(argc, argv);
		
	} else if (!strcmp("ps", argv[0])) {
		buildin_ps(argc, argv);

	} else if (!strcmp("clear", argv[0])) {
		buildin_clear(argc, argv);

	} else if (!strcmp("mkdir", argv[0])) {
		buildin_mkdir(argc, argv);

	} else if (!strcmp("rmdir", argv[0])) {
		buildin_rmdir(argc, argv);

	} else if (!strcmp("rm", argv[0])) {
		buildin_rm(argc, argv);

	} else if (!strcmp("help", argv[0])) {
		buildin_help(argc, argv);

	} else {
        // 如果是外部命令, 需要从磁盘上加载
		int32_t pid = fork();

		if (pid) {	   
            // 父进程
			int32_t status;
            // 此时子进程若没有执行 exit, my_shell会被阻塞, 不再响应键入的命令
			int32_t child_pid = wait(&status);          
			
			if (child_pid == -1) {     
                // 按理说程序正确的话不会执行到这句, fork 出的进程便是 shell 子进程
				PANIC("my_shell: no child\n");
			}

			printf("child_pid %d, it's status: %d\n", child_pid, status);

		} else {	   
            // 子进程
			make_clear_abs_path(argv[0], final_path);
			argv[0] = final_path;

			// 先判断下文件是否存在
			struct stat file_stat;
			memset(&file_stat, 0, sizeof(struct stat));
			
			if (stat(argv[0], &file_stat) == -1) {
				printf("my_shell: cannot access %s: No such file or directory\n", argv[0]);
				exit(-1);

			} else {
				execv(argv[0], argv);
			}

		}
    }
}



int argc = -1;
/*解析命令*/ 
void my_shell(void)
{
    cwd_cache[0] = '/';
    cwd_cache[1] = 0;
    while(1)
    {
        print_prompt();
        memset(cmd_line,0,cmd_len);
        memset(final_path,0,MAX_PATH_LEN);
        memset(argv,0,sizeof(char*) * MAX_ARG_NR);
        readline(cmd_line,cmd_len);
        if(cmd_line[0] == 0)
            continue;
        argc = -1;  
        argc = cmd_parse(cmd_line,argv,' ');
        if(argc == -1)
        {
            printf("num of arguments exceed %d\n",MAX_ARG_NR);
            continue;
        }
        if(!strcmp("ls",argv[0]))
            buildin_ls(argc,argv);
        else if(!strcmp("pwd",argv[0]))
            buildin_pwd(argc,argv);
        else if(!strcmp("ps",argv[0]))
            buildin_ps(argc,argv);
        else if(!strcmp("cd",argv[0]))
        {
            if(buildin_cd(argc,argv) != NULL)
            {
                memset(cwd_cache,0,MAX_PATH_LEN);//注意第三个参数长度不能大于数组长度
                strcpy(cwd_cache,final_path);
            }
        }
        else if(!strcmp("clear",argv[0]))
            buildin_clear(argc,argv);
        else if(!strcmp("mkdir",argv[0]))
            buildin_mkdir(argc,argv);
        else if(!strcmp("rmdir",argv[0]))
            buildin_rmdir(argc,argv);   
        else if(!strcmp("rm",argv[0]))
            buildin_rm(argc,argv); 
        else if(!strcmp("help", argv[0])) {
            buildin_help(argc, argv);
        }else{
              // 如果是外部命令,需要从磁盘上加载
            int32_t pid = fork();
            if(pid) {
                // 父进程
                int32_t status;
                // 此时子进程若没有执行 exit, my_shell 会被阻塞, 不再响应键入的命令
                int32_t child_pid = wait(&status);
                if (child_pid == -1) {
                    // 按理说程序正确的话不会执行到这句, fork 出的进程便是 shell 子进程
                    PANIC("my_shell: no child\n");
                }

                printf("child_pid %d, it's status: %d\n", child_pid, status);

            } else {
                // 子进程
                make_clear_abs_path(argv[0], final_path);
                argv[0] = final_path;

                // 先判断下文件是否存在
                struct stat file_stat;
                memset(&file_stat, 0, sizeof(struct stat));
                if(stat(argv[0], &file_stat) == -1) {
                    printf("my_shell: cannot access %s: No such file or directory\n", argv[0]);
                    exit(-1);

                } else {
                    execv(argv[0], argv);
                }
            }
        }
        
        int32_t arg_idx = 0;
        while (arg_idx < MAX_ARG_NR) {
            argv[arg_idx] = NULL;
            arg_idx++;
        }
    }

    PANIC("my_shell: should not be here");

}
/* 解析路径 
void my_shell(void) {
    cwd_cache[0] = '/';
    cwd_cache[1] = 0;
    int argc=-1;
    while(1) {
        print_prompt();
        memset(final_path, 0, MAX_PATH_LEN);
        memset(cmd_line, 0, MAX_PATH_LEN);
        readline(cmd_line, MAX_PATH_LEN);
        if(cmd_line[0] == 0) {
            // 若只键入了一个回车
            continue;
        }

        argc = -1;
        argc = cmd_parse(cmd_line, argv, ' ');
        if(argc == -1) {
            printf("num of arguments exceed %d\n", MAX_ARG_NR);
            continue;
        }

        char buf[MAX_PATH_LEN] = {0};
        int32_t arg_idx = 0;

        while (arg_idx < argc) {
            make_clear_abs_path(argv[arg_idx], buf);
            printf("%s -> %s\n", argv[arg_idx], buf);
            arg_idx++;
        }

    }

    PANIC("my_shell: should not be here");
}
*/ 
/* 解析字符
void my_shell(void)
{
    cwd_cache[0] = '/';
    int argc = -1;
    while(1)
    {
        print_prompt();
        memset(cmd_line,0,cmd_len);
        readline(cmd_line,cmd_len);
        if(cmd_line[0] == 0)
            continue;

        argc = -1;
        argc = cmd_parse(cmd_line,argv,' ');
        if(argc == -1)
        {
            printf("num of arguments exceed %d\n",MAX_ARG_NR);
            continue;
        }

        int32_t arg_idx = 0;
        while(arg_idx < argc)
        {
            printf("%s ",argv[arg_idx]);
            arg_idx++;
        }
        printf("\n");
    }
    PANIC("my_shell: should not be here");
}
*/

