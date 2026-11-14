
#include <zephyr/arch/cpu.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>

#define DT_DRV_COMPAT ti_tms570_flash_controller

#define DRV_REG   DT_INST_REG_ADDR(0)
#define HCLK_FREQ DT_PROP(DT_INST_CLOCKS_CTLR(0), clock_frequency)

#ifdef CONFIG_CLOCK_CONTROL
BUILD_ASSERT(CONFIG_FLASH_TMS570_INIT_PRIORITY < CONFIG_CLOCK_CONTROL_INIT_PRIORITY,
             "The flash wait states must be set before the PLL runs");
#endif

#define FRDCNTL_OFFSET      (0x00) /* Flash read control register */
#define FRDCNTL_ENPIPE      (1 << 0)
#define FRDCNTL_ASWSTEN     (1 << 4)
#define FRDCNTL_RWAIT_SHIFT (8)

/* Highest HCLK for each number of data wait states, from the datasheet */
#define DATA_WAIT_0_MAX (50000000)
#define DATA_WAIT_1_MAX (100000000)
#define DATA_WAIT_2_MAX (150000000)
#define ADDR_WAIT_0_MAX (150000000)

static int flash_tms570_init(const struct device *dev)
{
        uint32_t frdcntl = 0;
        uint32_t rwait = 3;

        ARG_UNUSED(dev);

        if (HCLK_FREQ <= DATA_WAIT_0_MAX) {
                /* Reset setting: non-pipelined, one data wait state */
                return 0;
        }

        if (HCLK_FREQ <= DATA_WAIT_1_MAX) {
                rwait = 1;
        } else if (HCLK_FREQ <= DATA_WAIT_2_MAX) {
                rwait = 2;
        }

        if (HCLK_FREQ > ADDR_WAIT_0_MAX) {
                frdcntl |= FRDCNTL_ASWSTEN;
        }

        frdcntl |= FRDCNTL_ENPIPE | (rwait << FRDCNTL_RWAIT_SHIFT);
        sys_write32(frdcntl, DRV_REG + FRDCNTL_OFFSET);

        return 0;
}

DEVICE_DT_INST_DEFINE(0, flash_tms570_init, NULL, NULL, NULL, PRE_KERNEL_1,
                      CONFIG_FLASH_TMS570_INIT_PRIORITY, NULL);
