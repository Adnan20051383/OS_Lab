#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/slab.h>    
#include <linux/list.h>      

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Adnan Heydari");
MODULE_DESCRIPTION("A simple Linux kernel module using linked list");
MODULE_VERSION("1.0");


struct birthday {
    int day;
    int month;
    int year;
    struct list_head list; 
};


static LIST_HEAD(birthday_list);

static int __init birthday_module_init(void)
{
    struct birthday *person;
    int i;

    printk(KERN_INFO "=== Birthday Module Loaded ===\n");

  
    for (i = 0; i < 5; i++) {
        person = kmalloc(sizeof(*person), GFP_KERNEL);
        if (!person) {
            printk(KERN_ALERT "Memory allocation failed for person %d\n", i);
            return -ENOMEM;
        }

        person->day = 10 + i;
        person->month = 1 + i;
        person->year = 2000 + i;

        INIT_LIST_HEAD(&person->list);  
        list_add_tail(&person->list, &birthday_list);  
    }

   
    printk(KERN_INFO "Iterating the birthday list:\n");
    struct birthday *ptr;
    list_for_each_entry(ptr, &birthday_list, list) {
        printk(KERN_INFO "Birthday: %02d/%02d/%04d\n", ptr->day, ptr->month, ptr->year);
    }

    return 0;
}


static void __exit birthday_module_exit(void)
{
    struct birthday *ptr, *next;

    printk(KERN_INFO "=== Birthday Module Unloading ===\n");
    printk(KERN_INFO "Iterating in reverse and deleting:\n");

    list_for_each_entry_reverse(ptr, &birthday_list, list) {
        printk(KERN_INFO "Removing: %02d/%02d/%04d\n", ptr->day, ptr->month, ptr->year);
    }


    list_for_each_entry_safe(ptr, next, &birthday_list, list) {
        list_del(&ptr->list);
        kfree(ptr);
    }

    printk(KERN_INFO "All birthdays removed and memory freed.\n");
}

module_init(birthday_module_init);
module_exit(birthday_module_exit);

