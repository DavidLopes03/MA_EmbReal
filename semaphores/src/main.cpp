#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(app);

static struct k_thread other_thread;
#define OTHER_THREAD_STACKSIZE 2048
K_THREAD_STACK_DEFINE(other_thread_stack, OTHER_THREAD_STACKSIZE);

K_SEM_DEFINE(SEM1, 1, 1)
K_SEM_DEFINE(SEM2, 0, 1)

static const uint32_t DELAY_MS = 1000;
static const uint8_t NUM_ITERATIONS = 5;

void other_thread_entry(void *p1, void *p2, void *p3) {
    ARG_UNUSED(p1); ARG_UNUSED(p2); ARG_UNUSED(p3);
    for (uint8_t i = 0; i < NUM_ITERATIONS; i++) {
        k_sem_take(&SEM1, K_FOREVER);
        printk("Iteration %d: SEM 1 taken by other thread\n", i);
        k_msleep(DELAY_MS);
        k_sem_give(&SEM2);
    }
}

int main(void) {
    int prio = k_thread_priority_get(k_current_get());
    uint32_t options = K_INHERIT_PERMS;

    #if CONFIG_USERSPACE == 1
        options |= K_USER;
    #endif

    // ÉTAPE 1 : Créer le thread mais NE PAS le démarrer tout de suite (K_FOREVER)
    k_tid_t other_thread_tid = k_thread_create(&other_thread, other_thread_stack, 
                                               OTHER_THREAD_STACKSIZE,
                                               other_thread_entry, NULL, NULL, NULL,
                                               prio, options, K_FOREVER);

    // ÉTAPE 2 : Donner les permissions AVANT le démarrage
    #if CONFIG_USERSPACE == 1
        // On donne accès au thread (other_thread_tid) pour les objets SEM1 et SEM2
        k_thread_access_grant(other_thread_tid, &SEM1, &SEM2);
    #endif

    // ÉTAPE 3 : Maintenant on peut lancer le thread
    k_thread_name_set(other_thread_tid, "Other Thread");
    k_thread_start(other_thread_tid);

    for (uint8_t i = 0; i < NUM_ITERATIONS; i++) {
        k_sem_take(&SEM2, K_FOREVER);
        printk("Iteration %d: SEM 2 taken by main thread\n", i);
        k_msleep(DELAY_MS);
        k_sem_give(&SEM1);
    }

    k_thread_join(other_thread_tid, K_FOREVER);
    printk("Done\n");
    return 0;
}
