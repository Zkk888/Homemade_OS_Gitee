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
   char buf[64] = {0};
   uint32_t fd = sys_open("/file1",O_CREAT);
   sys_close(fd);

//文件打开、关闭、写入、读取
   fd = sys_open("/file1",O_RDWR);
   printk("open /file1,fd:%d\n",fd);
   sys_write(fd,"hello,world\n",12); //新硬盘可以先存数据用 要是之前存过删掉即可
   sys_write(fd,"hello,world\n",12);
   sys_close(fd);

   fd = sys_open("/file1",O_RDONLY);
   int read_bytes = sys_read(fd,buf,7);
   printk("1_ read %d bytes:\n%s\n",read_bytes,buf);
   /*
   memset(buf,0,sizeof(buf));
   read_bytes = sys_read(fd,buf,7);
   printk("2_ read %d bytes:\n%s",read_bytes,buf);

   memset(buf,0,sizeof(buf));
   read_bytes = sys_read(fd,buf,2);
   printk("3_ read %d bytes:\n%s",read_bytes,buf);
    */

//文件读写指针定位
   /*
   printk("________ SEEK_SET 0 ________\n");
   sys_lseek(fd,0,SEEK_SET);
   memset(buf,0,sizeof(buf));
   read_bytes = sys_read(fd,buf,25);
   printk("4_ read %d bytes:\n%s",read_bytes,buf);

   printk("________ SEEK_SET 6 ________\n");
   */
   sys_lseek(fd,6,SEEK_SET);
   memset(buf,0,sizeof(buf));
   read_bytes = sys_read(fd,buf,5);
   printk("5_ read %d bytes:\n%s\n",read_bytes,buf);
   sys_close(fd);

//获取文件属性
   struct stat stat;
   sys_stat("/",&stat);
   /*
   printk("/'s info \n    i_no:%d\n    size:%d\n    filetype:%d\n",stat.st_ino,stat.st_size,stat.st_filetype);
   sys_stat("/dir1",&stat);
   printk("/dir1's info \n    i_no:%d\n    size:%d\n    filetype:%d\n",stat.st_ino,stat.st_size,stat.st_filetype);
   */
   sys_stat("/dir1/subdir1/file2",&stat);
   printk("/dir1/subdir1/file2's info \n    i_no:%d\n    size:%d\n    filetype:%d\n",stat.st_ino,stat.st_size,stat.st_filetype);

//文件删除
   fd = sys_open("/file1",O_RDWR);
   sys_write(fd,"hello,world\n",12);
   sys_close(fd);
   printk("/file1 delete %s!\n",sys_unlink("/file1") == 0 ? "done" : "fail");
   while(1);
   return 0;
}
