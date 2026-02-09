#include "app_config.h"

#include "system/includes.h"
#include "device/includes.h"
#include "asm/includes.h"
#include "server/audio_dev.h"

// 引入LED驱动头文件
#include "../../include/driver_led.h"

// *INDENT-OFF*

UART1_PLATFORM_DATA_BEGIN(uart1_data)
    .baudrate = 115200,
    .port = PORTUSB_A,
    .tx_pin = IO_PORT_USB_DPA,
    .rx_pin = IO_PORT_USB_DMA,
    .max_continue_recv_cnt = 512,
    .idle_sys_clk_cnt = 500000,
    .clk_src = PLL_48M,
    .flags = UART_DEBUG,
UART1_PLATFORM_DATA_END();

UART2_PLATFORM_DATA_BEGIN(uart2_data)
	.baudrate = 1000000,
	.port = PORT_REMAP,
	.output_channel = OUTPUT_CHANNEL0,
	.tx_pin = -1,
	.rx_pin = -1,
	.max_continue_recv_cnt = 1024,
	.idle_sys_clk_cnt = 500000,
	.clk_src = PLL_48M,
	.flags = UART_DEBUG,
UART2_PLATFORM_DATA_END();

// IO按键配置
#if TCFG_IOKEY_ENABLE

// 声明并初始化一下iokey_platform_data结构体，配置按键参数
struct iokey_port iokey_ports[6] = {

    // 上一首
    {
        .key_type.one_io = IO_PORTB_00, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_PREV
    },
    // 下一首
    {
        .key_type.one_io = IO_PORTC_00, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_NEXT
    },
    // 音量减
    {
        .key_type.one_io = IO_PORTC_07, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_VOLUME_DEC
    },
    // 音量加
    {
        .key_type.one_io = IO_PORTB_01, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_VOLUME_INC
    },

    // 播放暂停
    {
        .key_type.one_io = IO_PORTA_04, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_OK
    },
    // 断开/连接
    {
        .key_type.one_io = IO_PORTA_01, .connect_way = ONE_PORT_TO_LOW, .key_value = KEY_MODE
    },

};

struct iokey_platform_data iokey_data = {
    .enable = 1,
    .num = 6,
    .port = iokey_ports,
};

#endif


static const struct dac_platform_data dac_data = {
    .pa_mute_port = 0xff,
    .pa_mute_value = 0,
    .differ_output = 1,
    .hw_channel = 0x03,
    .ch_num = 1,	//差分只需开一个通道
    .vcm_init_delay_ms = 1000,
};
static const struct adc_platform_data adc_data = {
    .mic_channel = LADC_CH_MIC0_P_N | LADC_CH_MIC1_P | LADC_CH_MIC3_P, //P代表硬件MIC直接正端，N代表硬件MIC只接负端，P_N代表硬件MIC采用差分接法
    .mic_ch_num = 3, //其中MIC0作为差分MIC回采功放信号
    .all_channel_open = 1,
    .isel = 2,
};
static const struct audio_pf_data audio_pf_d = {
    .adc_pf_data = &adc_data,
    .dac_pf_data = &dac_data,
};
static const struct audio_platform_data audio_data = {
    .private_data = (void *)&audio_pf_d,
};


/************************** LOW POWER config ****************************/
static const struct low_power_param power_param = {
    .config         = TCFG_LOWPOWER_LOWPOWER_SEL,
    .btosc_disable  = TCFG_LOWPOWER_BTOSC_DISABLE,         //进入低功耗时BTOSC是否保持
    .vddiom_lev     = TCFG_LOWPOWER_VDDIOM_LEVEL,          //强VDDIO等级,可选：2.2V  2.4V  2.6V  2.8V  3.0V  3.2V  3.4V  3.6V
    .vddiow_lev     = TCFG_LOWPOWER_VDDIOW_LEVEL,          //弱VDDIO等级,可选：2.1V  2.4V  2.8V  3.2V
	.vdc14_dcdc 	= TRUE,	   							   //打开内部1.4VDCDC，关闭则用外部
    .vdc14_lev		= VDC14_VOL_SEL_LEVEL, 				   //VDD1.4V配置
	.sysvdd_lev		= SYSVDD_VOL_SEL_LEVEL,				   //内核、sdram电压配置
	.vlvd_enable	= TRUE,                                //TRUE电压复位使能
	.vlvd_value		= VLVD_SEL_25V,                        //低电压复位电压值
};

#if defined CONFIG_BT_ENABLE || defined CONFIG_WIFI_ENABLE
#include "wifi/wifi_connect.h"
const struct wifi_calibration_param wifi_calibration_param = {
    .xosc_l     = 0xb,// 调节晶振左电容
    .xosc_r     = 0xb,// 调节晶振右电容
    .pa_trim_data  ={1, 7, 4, 7, 11, 1, 7},// 根据MP测试生成PA TRIM值
};
#endif

REGISTER_DEVICES(device_table) = {
	{"uart1", &uart_dev_ops, (void *)&uart1_data },
	{"uart2", &uart_dev_ops, (void *)&uart2_data },
	{"audio", &audio_dev_ops, (void *)&audio_data },
};

#ifdef CONFIG_DEBUG_ENABLE
void debug_uart_init()
{
    uart_init(&uart2_data);
}
#endif

void board_early_init()
{
    dac_early_init(0, dac_data.differ_output ? (dac_data.ch_num > 1 ? 0xf : 0x3): dac_data.hw_channel, 1000);
    devices_init();
}

static void sleep_enter_callback(u8  step)
{
    if (step == 1) {
        dac_power_off();
    }
}

static void board_power_init(void)
{
    power_init(&power_param);

    power_set_callback(TCFG_LOWPOWER_LOWPOWER_SEL, sleep_enter_callback, NULL, NULL);

    power_keep_state(POWER_KEEP_RESET | POWER_KEEP_DACVDD);
}

void board_init()
{
    board_power_init();
    adc_init();
// #if TCFG_ADKEY_ENABLE
#if TCFG_IOKEY_ENABLE
    key_driver_init();
#endif
    // 调用LED灯组初始化
    Driver_LED_Init();
    void cfg_file_parse(void);
    cfg_file_parse();
}

