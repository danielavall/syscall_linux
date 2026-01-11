#include <linux/kernel.h>
#include <linux/syscalls.h>
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/delay.h>
#include <linux/sched.h>

// Definisi variabel global
#define BUFFER_SIZE 5
static int buffer[BUFFER_SIZE];
static int in = 0, out = 0, count = 0;
static struct semaphore mutex, empty, full;
static struct task_struct *producer_thread, *consumer_thread;
static int target_items = 0;

// Function Producer (Thread)
static int producer_func(void *data) {
    int i = 0;
    while (!kthread_should_stop() && i < target_items) {
        i++;
        if (down_interruptible(&empty)) break;
        if (down_interruptible(&mutex)) { up(&empty); break; }

        buffer[in] = i;
        in = (in + 1) % BUFFER_SIZE;
        count++;

        printk(KERN_INFO "[SYSCALL-PROD] Item %d diproduksi. Buffer: %d\n", i, count);

        up(&mutex);
        up(&full);
        ssleep(1);
    }
    return 0;
}

// Function Consumer (Thread)
static int consumer_func(void *data) {
    int i = 0;
    while (!kthread_should_stop() && i < target_items) {
        i++;
        if (down_interruptible(&full)) break;
        if (down_interruptible(&mutex)) { up(&full); break; }

        int item = buffer[out];
        out = (out + 1) % BUFFER_SIZE;
        count--;

        printk(KERN_INFO "[SYSCALL-CONS] Item %d dikonsumsi. Buffer: %d\n", item, count);

        up(&mutex);
        up(&empty);
        ssleep(1);
    }
    printk(KERN_INFO "[SYSCALL-STATS] Selesai! Target %d items tercapai.\n", target_items);
    return 0;
}

// --- INI SYSCALL BARUNYA ---
SYSCALL_DEFINE1(jalankan_prodcons, int, num_items) {
    printk(KERN_INFO "[SYSCALL] Syscall dipanggil user! Target: %d items\n", num_items);

    target_items = num_items;

    // Reset variabel
    in = 0; out = 0; count = 0;
    sema_init(&mutex, 1);
    sema_init(&empty, BUFFER_SIZE);
    sema_init(&full, 0);

    // Jalankan thread di background
    producer_thread = kthread_run(producer_func, NULL, "k_prod_sys");
    consumer_thread = kthread_run(consumer_func, NULL, "k_cons_sys");

    if (IS_ERR(producer_thread) || IS_ERR(consumer_thread)) {
        return -1; // Gagal
    }

    return 0; // Sukses
}	
