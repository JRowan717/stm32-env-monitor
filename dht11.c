#include "dht11.h"

/* 用 DWT 周期计数做微秒延时，72MHz 下精确。调用前确保 SystemClock 已配置。 */
static void delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    while ((uint32_t)(DWT->CYCCNT - start) < ticks) { }
}

static void dht_output(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = DHT11_PIN;
    g.Mode = GPIO_MODE_OUTPUT_OD;   /* 开漏，靠上拉拉高，符合单总线 */
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(DHT11_PORT, &g);
}

static void dht_input(void)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = DHT11_PIN;
    g.Mode = GPIO_MODE_INPUT;
    g.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(DHT11_PORT, &g);
}

/* 等待电平变为 level，timeout_us 内没等到返回 -1 */
static int wait_level(GPIO_PinState level, uint32_t timeout_us)
{
    uint32_t t = 0;
    while (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) != level) {
        if (++t > timeout_us) return -1;
        delay_us(1);
    }
    return 0;
}

int DHT11_Read(DHT11_Data *out)
{
    uint8_t buf[5] = {0};

    /* 首次调用时开启 DWT */
    if (!(CoreDebug->DEMCR & CoreDebug_DEMCR_TRCENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0;
        DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    }

    /* 主机起始信号：拉低 >=18ms，再拉高 20~40us 后释放 */
    dht_output();
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(DHT11_PORT, DHT11_PIN, GPIO_PIN_SET);
    delay_us(30);
    dht_input();

    /* 传感器响应：低 80us + 高 80us */
    if (wait_level(GPIO_PIN_RESET, 100) != 0) return -1;
    if (wait_level(GPIO_PIN_SET,   100) != 0) return -2;
    if (wait_level(GPIO_PIN_RESET, 100) != 0) return -3;

    /* 40 bit：每位先低 50us，高电平 ~26us=0，~70us=1 */
    for (int i = 0; i < 40; i++) {
        if (wait_level(GPIO_PIN_SET, 80) != 0) return -4;
        delay_us(40);  /* 40us 后仍为高 => 1 */
        buf[i / 8] <<= 1;
        if (HAL_GPIO_ReadPin(DHT11_PORT, DHT11_PIN) == GPIO_PIN_SET) {
            buf[i / 8] |= 1;
            if (wait_level(GPIO_PIN_RESET, 80) != 0) return -5;
        }
    }

    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4]) return -6;

    out->humidity_int    = buf[0];
    out->humidity_dec    = buf[1];
    out->temperature_int = buf[2];
    out->temperature_dec = buf[3];
    return 0;
}
