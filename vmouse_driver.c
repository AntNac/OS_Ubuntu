#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/input.h>
#include <linux/keyboard.h>

//Wymagana licencja GPL
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antoni Naczke");
MODULE_DESCRIPTION("Virtual Mouse Driver controlled by Keyboard");

static struct input_dev *vmouse_dev;
static struct notifier_block kbd_nb;

#define MOVE_STEP 10

//Wysylamy ruch do podsystemu inputu
static void move_mouse(int dx, int dy) {
    if (!vmouse_dev) return;

    input_report_rel(vmouse_dev, REL_X, dx);
    input_report_rel(vmouse_dev, REL_Y, dy);
    input_sync(vmouse_dev);
}

//Naciskamy lewy przycisk myszy
static void left_click_dwon(void) {
    if (!vmouse_dev) return;
    
    input_report_key(vmouse_dev, BTN_LEFT, 1);
    input_sync(vmouse_dev);
}

//Puszczamy lewy przycisk myszy
static void left_click_up(void) {
    if (!vmouse_dev) return;
    
    input_report_key(vmouse_dev, BTN_LEFT, 0);
    input_sync(vmouse_dev);
}

//Naciskamy prawy przycisk myszy
static void right_click_down(void) {
    if (!vmouse_dev) return;
    
    input_report_key(vmouse_dev, BTN_RIGHT, 1);
    input_sync(vmouse_dev);
}

//Puszczamy prawy przycisk myszy
static void right_click_up(void) {
    if (!vmouse_dev) return;
    
    input_report_key(vmouse_dev, BTN_RIGHT, 0);
    input_sync(vmouse_dev);
}

//Funkcja Callback do przechwytywania klawiatury 
static int keyboard_event_handler(struct notifier_block *nblock, unsigned long code, void *_param) {
    struct keyboard_notifier_param *param = _param;

    if (code == KBD_KEYCODE) {

        if(param->down){

            switch (param->value) {
                case 72: // Numpad 8 - gora
                    move_mouse(0, -MOVE_STEP);
                    return NOTIFY_OK; 
                case 76: // Numpad 2 - dol
                    move_mouse(0, MOVE_STEP);
                    return NOTIFY_OK;
                case 75: // Numpad 4 - lewo
                    move_mouse(-MOVE_STEP, 0);
                    return NOTIFY_OK;
                case 77: // Numpad 6 - prawo
                    move_mouse(MOVE_STEP, 0);
                    return NOTIFY_OK;
                case 71: // Numpad 7 - left click
                    left_click_dwon();
                    return NOTIFY_OK;
                case 73: // Numpad 9 - right click
                    right_click_down();
                    return NOTIFY_OK;
            }
        }else{
            switch (param->value) {
                case 71: // Numpad 7 - left click
                    left_click_up();
                    return NOTIFY_OK;
                case 73: // Numpad 9 - right click
                    right_click_up();
                    return NOTIFY_OK;
            }
        }
    }
    return NOTIFY_OK;
}

// Inicjalizacja modułu
static int __init vmouse_init(void) {
    int error;

    printk(KERN_INFO "VMouse: Tworze sie\n");

    //Alokacja pamieci
    vmouse_dev = input_allocate_device();
    if (!vmouse_dev) {
        printk(KERN_ERR "VMouse: Blad (nie udalo sie zaalokowac pamieci)\n");
        return -ENOMEM;
    }

    vmouse_dev->name = "Virtual Kernel Mouse";
    vmouse_dev->phys = "vmouse/input0";

    //Podpinamy się pod BUS virtualych urzadzen 
    vmouse_dev->id.bustype = BUS_VIRTUAL;
    
    //Ustawiomy flage obsługi eventu naciskania przyciskow 
    set_bit(EV_KEY, vmouse_dev->evbit);

    //Ustawiomy flage ruchu ruchu relative
    set_bit(EV_REL, vmouse_dev->evbit);
    
    //Flagi lewego i prawego przycisku
    set_bit(BTN_LEFT, vmouse_dev->keybit);
    set_bit(BTN_RIGHT, vmouse_dev->keybit);

    //Flagi osi ruchu
    set_bit(REL_X, vmouse_dev->relbit);
    set_bit(REL_Y, vmouse_dev->relbit);

    //Rejestrujemy urzadzenie
    error = input_register_device(vmouse_dev);
    if (error) {
        printk(KERN_ERR "VMouse: Blad (nie zarejestrowalismy nowego uzadzenia inputu)\n");
        input_free_device(vmouse_dev);
        return error;
    }

    //Podpinamy nasza funkcje do notifier_call klawiatury
    kbd_nb.notifier_call = keyboard_event_handler;
    register_keyboard_notifier(&kbd_nb);

    printk(KERN_INFO "VMouse: Sterownik aktywny\n");
    return 0;
}

//Usuwanie sterownika
static void __exit vmouse_exit(void) {
    unregister_keyboard_notifier(&kbd_nb);
    input_unregister_device(vmouse_dev);
    printk(KERN_INFO "VMouse: Sterownik odinstalowany.\n");
}

module_init(vmouse_init);
module_exit(vmouse_exit);
