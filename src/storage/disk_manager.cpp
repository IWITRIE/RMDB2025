/* Copyright (c) 2023 Renmin University of China
RMDB is licensed under Mulan PSL v2.
You can use this software according to the terms and conditions of the Mulan PSL v2.
You may obtain a copy of Mulan PSL v2 at:
        http://license.coscl.org.cn/MulanPSL2
THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
See the Mulan PSL v2 for more details. */

#include "storage/disk_manager.h"

#include <assert.h>   // for assert
#include <string.h>   // for memset
#include <sys/stat.h> // for stat
#include <unistd.h>   // for lseek

#include "defs.h"

DiskManager::DiskManager() { memset(fd2pageno_, 0, MAX_FD * (sizeof(std::atomic<page_id_t>) / sizeof(char))); }

/**
 * @description: 将数据写入文件的指定磁盘页面中
 * @param {int} fd 磁盘文件的文件句柄
 * @param {page_id_t} page_no 写入目标页面的page_id
 * @param {char} *offset 要写入磁盘的数据
 * @param {int} num_bytes 要写入磁盘的数据大小
 */
void DiskManager::write_page(int fd, page_id_t page_no, const char *offset, int num_bytes)
{
    // Todo:
    // 1.lseek()定位到文件头，通过(fd,page_no)可以定位指定页面及其在磁盘文件中的偏移量
    // 2.调用write()函数
    // 注意write返回值与num_bytes不等时 throw InternalError("DiskManager::write_page Error");

    // 这里页面数是从0开始吗？
    // SEEK_SET参数是指从文件开头开始便宜，然后page_no

    off_t offset_tmp = page_no * PAGE_SIZE;

    if (lseek(fd, offset_tmp, SEEK_SET) == -1)
    {
        throw UnixError(); // 定位文件失败，抛出异常
    }

    ssize_t bytes_write = write(fd, offset, num_bytes); // 写入数据到文件中

    if (bytes_write != num_bytes)
    {
        throw InternalError("DiskManager::write_page Error"); // 写入数据失败，抛出异常
    }
}

/**
 * @description: 读取文件中指定编号的页面中的部分数据到内存中
 * @param {int} fd 磁盘文件的文件句柄
 * @param {page_id_t} page_no 指定的页面编号
 * @param {char} *offset 读取的内容写入到offset中
 * @param {int} num_bytes 读取的数据量大小
 */
void DiskManager::read_page(int fd, page_id_t page_no, char *offset, int num_bytes)
{
    // Todo:
    // 1.lseek()定位到文件头，通过(fd,page_no)可以定位指定页面及其在磁盘文件中的偏移量
    // 2.调用read()函数
    // 注意read返回值与num_bytes不等时，throw InternalError("DiskManager::read_page Error");

    off_t offset_tmp = page_no * PAGE_SIZE;

    if (lseek(fd, offset_tmp, SEEK_SET) == -1)
    {
        throw UnixError(); // 定位文件失败，抛出异常
    }

    ssize_t bytes_read = read(fd, offset, num_bytes); // 从文件中读取数据到内存中
    if (bytes_read != num_bytes)
    {
        throw InternalError("DiskManager::read_page Error"); // 读取数据失败，抛出异常
    }
}

/**
 * @description: 分配一个新的页号
 * @return {page_id_t} 分配的新页号
 * @param {int} fd 指定文件的文件句柄
 */
page_id_t DiskManager::allocate_page(int fd)
{
    // 简单的自增分配策略，指定文件的页面编号加1
    if(!(fd >= 0 && fd < MAX_FD)){
        throw InternalError("DiskManager::allocate_page Error: fd out of range"); // 文件句柄超出范围
    }
    // 原子自增，返回自增前的值
    return fd2pageno_[fd].fetch_add(1);
}

void DiskManager::deallocate_page(__attribute__((unused)) page_id_t page_id) {}

bool DiskManager::is_dir(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

void DiskManager::create_dir(const std::string &path)
{
    // Create a subdirectory
    std::string cmd = "mkdir " + path;
    if (system(cmd.c_str()) < 0)
    { // 创建一个名为path的目录
        throw UnixError();
    }
}

void DiskManager::destroy_dir(const std::string &path)
{
    std::string cmd = "rm -r " + path;
    if (system(cmd.c_str()) < 0)
    {
        throw UnixError();
    }
}

/**
 * @description: 判断指定路径文件是否存在
 * @return {bool} 若指定路径文件存在则返回true
 * @param {string} &path 指定路径文件
 */
bool DiskManager::is_file(const std::string &path)
{
    // 用struct stat获取文件信息
    struct stat st;
    return stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

/**
 * @description: 用于创建指定路径文件
 * @return {*}
 * @param {string} &path
 */
void DiskManager::create_file(const std::string &path)
{
    // Todo:
    // 调用open()函数，使用O_CREAT模式
    // 注意不能重复创建相同文件
    if (is_file(path))
    {
        throw FileExistsError(path); // 文件已存在，抛出异常
                                     // return; // 文件已存在，直接返回
    }

    // int fd = open(path.c_str(), O_CREAT | O_RDWR, 0644);// 0644表示文件权限
    int fd = open(path.c_str(), O_CREAT | O_RDWR, 0644);

    if (fd < 0)
    {
        throw UnixError(); // 打开文件失败，抛出异常
    }
    close(fd); // 关闭文件描述符
    // close_file(fd);
}

/**
 * @description: 删除指定路径的文件
 * @param {string} &path 文件所在路径
 */
void DiskManager::destroy_file(const std::string &path)
{
    // Todo:
    // 调用unlink()函数
    // 注意不能删除未关闭的文件

    // 不能删除不存在的文件
    if (!is_file(path))
    {
        throw FileNotFoundError(path); // 文件不存在，抛出异常
    }

    // 不能删除打开的文件
    if (path2fd_.find(path) != path2fd_.end())
    {
        throw FileNotClosedError(path); // 文件未关闭，抛出异常
    }

    // 删除文件
    if (unlink(path.c_str()) != 0)
    {
        throw UnixError(); // 删除文件失败，抛出异常
    }
    return;
}

/**
 * @description: 打开指定路径文件
 * @return {int} 返回打开的文件的文件句柄
 * @param {string} &path 文件所在路径
 */
int DiskManager::open_file(const std::string &path)
{
    // Todo:
    // 调用open()函数，使用O_RDWR模式
    // 注意不能重复打开相同文件，并且需要更新文件打开列表
    // 这里不存在的打开了需要不要创建呢？，这里先假设不需要

    if (!is_file(path))
    {                                  // 不能打开不存在的文件
        throw FileNotFoundError(path); // 文件不存在，抛出异常
    }

    if (path2fd_.find(path) != path2fd_.end())
    {                                   // 不能重复打开相同文件
        throw FileNotClosedError(path); // 文件已打开，抛出异常
    }

    int fd = open(path.c_str(), O_RDWR, 0644); // 打开文件，返回文件描述符
    if (fd < 0)
    {
        throw UnixError(); // 打开文件失败，抛出异常
    }

    fd2path_[fd] = path; // 更新文件打开列表
    path2fd_[path] = fd; // 更新文件打开列表

    return fd;
}

/**
 * @description:用于关闭指定路径文件
 * @param {int} fd 打开的文件的文件句柄
 */
void DiskManager::close_file(int fd)
{
    // Todo:
    // 调用close()函数
    // 注意不能关闭未打开的文件，并且需要更新文件打开列表
    std::string path = get_file_name(fd); // 获取文件名,这里不报错说明就是已经打开的文件

    // close(fd); // 关闭文件描述符
    if (close(fd) < 0)
    {
        throw InternalError("File fail to close"); // 关闭文件失败，抛出异常
    }
    auto it1 = fd2path_.find(fd);
    auto it2 = path2fd_.find(path);
    if (it1 != fd2path_.end())
        fd2path_.erase(it1); // 更新文件打开列表
    if (it2 != path2fd_.end())
        path2fd_.erase(it2); // 更新文件打开列表
    // fd2path_.erase(fd);   // 更新文件打开列表
    // path2fd_.erase(path); // 更新文件打开列表
    // 感觉这里不需要重制，打开的时候无法获取到fd2pageno_的值
    // fd2pageno_[fd].fetch_and(0); // 重置文件已分配页面个数

    return;
}

/**
 * @description: 获得文件的大小
 * @return {int} 文件的大小
 * @param {string} &file_name 文件名
 */
int DiskManager::get_file_size(const std::string &file_name)
{
    struct stat stat_buf;
    int rc = stat(file_name.c_str(), &stat_buf);
    return rc == 0 ? stat_buf.st_size : -1;
}

/**
 * @description: 根据文件句柄获得文件名
 * @return {string} 文件句柄对应文件的文件名
 * @param {int} fd 文件句柄
 */
std::string DiskManager::get_file_name(int fd)
{
    if (!fd2path_.count(fd))
    {
        throw FileNotOpenError(fd);
    }
    return fd2path_[fd];
}

/**
 * @description:  获得文件名对应的文件句柄
 * @return {int} 文件句柄
 * @param {string} &file_name 文件名
 */
int DiskManager::get_file_fd(const std::string &file_name)
{
    if (!path2fd_.count(file_name))
    {
        return open_file(file_name);
    }
    return path2fd_[file_name];
}

std::string DiskManager::fd2filename(int fd)
{
    if (!fd2path_.count(fd))
    {
        throw FileNotOpenError(fd);
    }
    return fd2path_[fd];
}

/**
 * @description:  读取日志文件内容
 * @return {int} 返回读取的数据量，若为-1说明读取数据的起始位置超过了文件大小
 * @param {char} *log_data 读取内容到log_data中
 * @param {int} size 读取的数据量大小
 * @param {int} offset 读取的内容在文件中的位置
 */
int DiskManager::read_log(char *log_data, int size, int offset)
{
    // read log file from the previous end
    if (log_fd_ == -1)
    {
        log_fd_ = open_file(LOG_FILE_NAME);
    }
    int file_size = get_file_size(LOG_FILE_NAME);
    if (offset > file_size)
    {
        return -1;
    }

    size = std::min(size, file_size - offset);
    if (size == 0)
        return 0;
    lseek(log_fd_, offset, SEEK_SET);
    ssize_t bytes_read = read(log_fd_, log_data, size);
    assert(bytes_read == size);
    return bytes_read;
}

/**
 * @description: 写日志内容
 * @param {char} *log_data 要写入的日志内容
 * @param {int} size 要写入的内容大小
 */
void DiskManager::write_log(char *log_data, int size)
{
    if (log_fd_ == -1)
    {
        log_fd_ = open_file(LOG_FILE_NAME);
    }

    // write from the file_end
    lseek(log_fd_, 0, SEEK_END);
    ssize_t bytes_write = write(log_fd_, log_data, size);
    if (bytes_write != size)
    {
        throw UnixError();
    }
}
int DiskManager::read_checkpoint(lsn_t &checkpoint_lsn)
{
    // 1. Open the checkpoint file
    // Check if the file exists
    if (!is_file(RESTART_FILE_NAME))
    {
        // If the file does not exist, return 0
        return 0;
    }
    int fd = open_file(RESTART_FILE_NAME);

    // 2. Read the checkpoint data from the file
    int file_size = get_file_size(RESTART_FILE_NAME);
    if (file_size == -1)
    {
        throw InternalError("DiskManager::read_checkpoint: get_file_size failed");
    }
    lseek(fd, 0, SEEK_SET);
    char *checkpoint_data = new char[file_size];
    ssize_t bytes_read = read(fd, checkpoint_data, file_size);
    if (bytes_read != file_size)
    {
        throw InternalError("DiskManager::read_checkpoint: read failed");
    }

    // 3. Close the file
    close_file(fd);

    checkpoint_lsn = *(lsn_t *)checkpoint_data;
    delete[] checkpoint_data;
    return file_size;
}


// 用一个文件去储存上一次静态检查点的信息
void DiskManager::write_checkpoint(lsn_t checkpoint_lsn)
{
    char *checkpoint_data = (char *)&checkpoint_lsn;

    // 1. Open the checkpoint file
    // Check if the file exists
    if (!is_file(RESTART_FILE_NAME))
    {
        // If the file does not exist, create it
        create_file(RESTART_FILE_NAME);
    }
    // file exists, open it
    int fd = open_file(RESTART_FILE_NAME);

    // 2. Write the checkpoint data to the file
    lseek(fd, 0, SEEK_SET);
    ssize_t bytes_write = write(fd, checkpoint_data, sizeof(lsn_t));

    if (bytes_write != sizeof(lsn_t))
    {
        throw InternalError("DiskManager::write_checkpoint: write failed");
    }

    // 3. Close the file
    close_file(fd);
}