#include "print.h"
#include "init.h"
#include "debug.h"
#include "string.h"
#include "memory.h"
#include "../thread/thread.h"
#include "interrupt.h"
#include "../device/console.h"
#include "../device/ioqueue.h"
#include "../device/keyboard.h"
#include "../userprog/process.h"
#include "../lib/user/syscall.h"
#include "../userprog/syscall-init.h"
#include "../lib/stdio.h"
#include "../lib/kernel/stdio-kernel.h"
#include "../fs/fs.h"
#include "../fs/file.h"

int main(void)
{

//初始化
   put_str("I am kernel\n");
   init_all();
   intr_enable();

//创建目录
   /*
   printk("/dir1/subdir1 create %s!\n",(sys_mkdir("/dir1/subdir1") == 0) ? "done" : "fail");
   printk("/dir1 create %s!\n",(sys_mkdir("/dir1") == 0) ? "done" : "fail");
   printk("/dir1/subdir1 create %s!\n",(sys_mkdir("/dir1/subdir1") == 0) ? "done" : "fail");
   int fd = sys_open("/dir1/subdir1/file2",O_CREAT | O_RDWR);
   if(fd != -1)
   {
        printk("/dir1/subdir1/file2 create done!\n");
        sys_write(fd,"Catch me if u can!\n",19);
        sys_lseek(fd,0,SEEK_SET);
        char buf[32] = {0};
        sys_read(fd,buf,19);
        printf("/dir1/subdir1/file2 says:\n%s",buf);
        sys_close(fd);
   }
   */

//目录遍历
   struct dir* p_dir = sys_opendir("/dir1/subdir1");
   struct dir_entry* dir_e = NULL;
   if(p_dir)
   {
       printf("/dir1/subdir1 open done!\ncontent:\n");
       char* type = NULL;
       while((dir_e = sys_readdir(p_dir)))
       {
           if(dir_e->f_type == FT_REGULAR)
           {
               type = "regular";
           }
           else	type = "directory";
           printk("      %s   %s\n",type,dir_e->filename);
       }
       if(sys_closedir(p_dir) == 0)
           printk("/dir1/subdir1 close done!\n");
       else
           printk("/dir1/subdir1 close fail!\n");
   }
   else printf("/dir1/subdir1 open fail\n\n");

//目录删除
   printk("try to delete nonempty directory /dir1/subdir1\n");
   if(sys_rmdir("/dir1/subdir1") == -1)
   	printk("sys_rmdir: /dir/subdir1 delete fail\n");

   printk("try to delete directory /dir1/subdir1/file2\n");
   if(sys_rmdir("/dir1/subdir1/file2") == -1)
   	printk("sys_rmdir: /dir/subdir1/file2 delete fail\n");

   if(sys_unlink("/dir1/subdir1/file2") == -1)
   	printk("sys_unlink: /dir/subdir1/file2 delete fail\n");
   else
   	printk("sys_unlink: /dir/subdir1/file2 delete done\n");

   printk("try to delete directory /dir1/subdir1 again\n");
   if(sys_rmdir("/dir1/subdir1") == -1)
   	printk("sys_rmdir: /dir/subdir1 delete fail\n");
   else
        printk("sys_rmdir:/dir1/subdir1 delete done!\n");

//任务工作目录
   char cwd_buf[32] = {0};
   sys_getcwd(cwd_buf,32);
   printf("cwd:%s\n",cwd_buf);
   sys_chdir("/dir1/subdir1");
   printf("cwd has changed now is /dir1/subdir1\n");
   sys_getcwd(cwd_buf,32);
   printf("cwd:%s\n",cwd_buf);

   while(1);
   return 0;
}

