#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/moduleparam.h>   
#include <linux/stat.h>          


static short short_val = 1;
module_param(short_val, short, 0660);
MODULE_PARM_DESC(short_val, "A short integer parameter");

static int int_val = 100;
module_param(int_val, int, 0660);
MODULE_PARM_DESC(int_val, "An integer parameter");

static long long_val = 9999;
module_param(long_val, long, 0660);
MODULE_PARM_DESC(long_val, "A long integer parameter");

static char *string_val = "default";
module_param(string_val, charp, 0660);
MODULE_PARM_DESC(string_val, "A string parameter");


static int int_array[5] = {0, 1, 2, 3, 4};
static int arr_argc = 0;
module_param_array(int_array, int, &arr_argc, 0660);
MODULE_PARM_DESC(int_array, "An integer array parameter");


static int __init param_module_init(void)
{
    int i;
    printk(KERN_INFO "=== Param Module Loaded ===\n");
    printk(KERN_INFO "short_val = %hd\n", short_val);
    printk(KERN_INFO "int_val = %d\n", int_val);
    printk(KERN_INFO "long_val = %ld\n", long_val);
    printk(KERN_INFO "string_val = %s\n", string_val);

    for (i = 0; i < arr_argc; i++)
        printk(KERN_INFO "int_array[%d] = %d\n", i, int_array[i]);

    return 0;
}


static void __exit param_module_exit(void)
{
    printk(KERN_INFO "=== Param Module Unloaded ===\n");
}

module_init(param_module_init);
module_exit(param_module_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Adnan Heydari");
MODULE_DESCRIPTION("Kernel module with multiple parameter types");

