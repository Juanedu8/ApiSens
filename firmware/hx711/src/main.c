#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/irq.h>

#include <stdint.h>
#include <errno.h>

#define HX_DOUT_NODE DT_NODELABEL(dout)
#define HX_SCK_NODE  DT_NODELABEL(sck)

static const struct gpio_dt_spec dout =
    GPIO_DT_SPEC_GET(HX_DOUT_NODE, gpios);

static const struct gpio_dt_spec sck =
    GPIO_DT_SPEC_GET(HX_SCK_NODE, gpios);

/* Lectura cruda del HX711: canal A, ganancia 128 */
static int hx711_read(int32_t *result)
{
    uint32_t value = 0;
    int ret;

    /* Esperar hasta 1 segundo por una conversion */
    int64_t deadline = k_uptime_get() + 1000;

    while (1) {
        ret = gpio_pin_get_dt(&dout);

        if (ret < 0) {
            return ret;
        }

        if (ret == 0) {
            break;
        }

        if (k_uptime_get() >= deadline) {
            return -ETIMEDOUT;
        }

        k_msleep(1);
    }

    /* Mantener los pulsos de reloj libres de interrupciones */
    unsigned int key = irq_lock();

    for (int i = 0; i < 24; i++) {
        ret = gpio_pin_set_dt(&sck, 1);

        if (ret < 0) {
            break;
        }

        k_busy_wait(2);

        ret = gpio_pin_get_dt(&dout);

        gpio_pin_set_dt(&sck, 0);
        k_busy_wait(2);

        if (ret < 0) {
            break;
        }

        value = (value << 1) | (uint32_t)ret;
    }

    if (ret >= 0) {
        /* Pulso 25: siguiente lectura en canal A */
        ret = gpio_pin_set_dt(&sck, 1);
        k_busy_wait(2);
        gpio_pin_set_dt(&sck, 0);
    }

    irq_unlock(key);

    if (ret < 0) {
        return ret;
    }

    /* Extension del signo de 24 a 32 bits */
    if (value & 0x800000) {
        value |= 0xFF000000;
    }

    *result = (int32_t)value;

    return 0;
}

int main(void)
{
    printk("\n================================\n");
    printk("    ApiSens - Sensor de peso\n");
    printk("          HX711\n");
    printk("================================\n");

    if (!gpio_is_ready_dt(&dout) ||
        !gpio_is_ready_dt(&sck)) {
        printk("ERROR: GPIO no disponible\n");
        return 0;
    }

    int ret = gpio_pin_configure_dt(&dout, GPIO_INPUT);

    if (ret < 0) {
        printk("ERROR configurando DOUT: %d\n", ret);
        return 0;
    }

    ret = gpio_pin_configure_dt(&sck, GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        printk("ERROR configurando SCK: %d\n", ret);
        return 0;
    }

    printk("GPIO configurados correctamente\n");
    printk("Iniciando lecturas...\n\n");

    while (1) {
        int32_t lectura = 0;

        ret = hx711_read(&lectura);

        if (ret == 0) {
    	const int32_t offset = -20700;
    	const int32_t factor = 211667;

    	int64_t diferencia = (int64_t)lectura - offset;
    	int32_t peso_gramos = (int32_t)(
        	diferencia * 1000 / factor
    	);

    	printk("RAW: %ld | Peso: %ld g\n",
        	(long)lectura,
           	(long)peso_gramos);
	} else {
    		printk("ERROR HX711: %d\n", ret);
	}

        k_msleep(500);
    }

    return 0;
}
