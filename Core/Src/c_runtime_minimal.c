/*
 * 当前工作机上的裸机 GCC 没有带完整 newlib，所以工程按 freestanding 模式链接。
 * 本项目目前也没有 C++ 全局构造函数，因此保留一个空的 `__libc_init_array()`
 * 就足够配合导入的 STM32 启动文件完成启动链路。
 */
void __libc_init_array(void)
{
}
