/* generated common source file - do not edit */
#include "common_data.h"


cmt_instance_ctrl_t g_timer0_ctrl;
const timer_cfg_t g_timer0_cfg =
{
    .mode                = TIMER_MODE_PERIODIC,
    /* Actual period: 0.001 seconds. */ .period_counts = (uint32_t) 0x249f, .source_div = (timer_source_div_t)3,
    .channel             = 0,
    .p_callback          = rm_lwip_sys_baremetal_timer_callback,
    .p_context           = NULL,
    .p_extend            = NULL,
    .cycle_end_ipl       = (2),
#if defined(VECTOR_NUMBER_CMT0_CMI)
    .cycle_end_irq       = VECTOR_NUMBER_CMT0_CMI,
#else
    .cycle_end_irq = FSP_INVALID_VECTOR,
#endif
};
/* Instance structure to use this module. */
const timer_instance_t g_timer0 =
{
    .p_ctrl        = &g_timer0_ctrl,
    .p_cfg         = &g_timer0_cfg,
    .p_api         = &g_timer_on_cmt
};
rm_lwip_sys_baremetal_ctrl_t lwip_sys_baremetal_ctrl;
rm_lwip_sys_baremetal_cfg_t  lwip_sys_baremetal_cfg =
{
    .p_timer_instance = &g_timer0
};

rm_lwip_sys_baremetal_instance_t lwip_sys_baremetal_instance =
{
    .p_ctrl = &lwip_sys_baremetal_ctrl,
    .p_cfg  = &lwip_sys_baremetal_cfg
};

rm_lwip_sys_baremetal_instance_t * rm_lwip_sys_baremetal_set_instance(void)
{
    return &lwip_sys_baremetal_instance;
}
const ether_phy_lsi_cfg_t g_rmac_phy_lsi0 =
{
    .address           = 0,
    .type              = ETHER_PHY_LSI_TYPE_KIT_COMPONENT,
    .tx_clk_delay      = ETHER_PHY_LSI_TX_CLK_DELAY_DEFAULT,
    .rx_clk_delay      = ETHER_PHY_LSI_RX_CLK_DELAY_DEFAULT,
};
rmac_phy_instance_ctrl_t g_rmac_phy0_ctrl;
#define FSP_NOT_DEFINED (1)
const rmac_phy_extended_cfg_t g_rmac_phy0_extended_cfg =
{
    .p_target_init                     = NULL,
    .p_target_link_partner_ability_get = NULL,
    .frame_format                      = RMAC_PHY_FRAME_FORMAT_MDIO,
    .mdc_clock_rate                    = 2500000,
    .mdio_hold_time                    = 1,
    .mdio_capture_time                 = 1,
    .p_phy_lsi_cfg_list = {
#if (FSP_NOT_DEFINED != g_rmac_phy_lsi0)
    	&g_rmac_phy_lsi0,
#else
    	NULL,
#endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
#if (FSP_NOT_DEFINED != FSP_NOT_DEFINED)
    	&FSP_NOT_DEFINED,
#else
    	NULL,
#endif
#endif
    },
    .default_phy_lsi_cfg_index = 0,
#if BSP_FEATURE_ESWM_SUPPORT_FRAME_PREEMPTION
    .frame_preemption_enable = false,
    .frame_preemption_verification_interval = 10,
#endif
    .easi_irq =
    {
    #if defined(VECTOR_NUMBER_ETHER_EASI0)
        VECTOR_NUMBER_ETHER_EASI0,
    #else
        FSP_INVALID_VECTOR,
    #endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if defined(VECTOR_NUMBER_ETHER_EASI1)
        VECTOR_NUMBER_ETHER_EASI1,
    #else
        FSP_INVALID_VECTOR,
    #endif
#endif
    },
    .easi_ipl =
    {
        (0),
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        (0),
#endif
    },
    .p_callback = NULL,
    .p_context = NULL,
};
#undef FSP_NOT_DEFINED

const ether_phy_cfg_t g_rmac_phy0_cfg =
{

    .channel                   = 0,
    .phy_reset_wait_time       = 0x00020000,
    .mii_bit_access_wait_time  = 0,
    .flow_control              = ETHER_PHY_FLOW_CONTROL_DISABLE,
    .mii_type                  = ETHER_PHY_MII_TYPE_MII,
    .p_context                 = NULL,
    .p_extend                  = &g_rmac_phy0_extended_cfg,

};
/* Instance structure to use this module. */
const ether_phy_instance_t g_rmac_phy0 =
{
    .p_ctrl        = &g_rmac_phy0_ctrl,
    .p_cfg         = &g_rmac_phy0_cfg,
    .p_api         = &g_ether_phy_on_rmac_phy
};
layer3_switch_instance_ctrl_t g_layer3_switch0_ctrl;

uint8_t g_layer3_switch0_mac_address_port0[6] = { 0x02,0x52,0x58,0x74,0x4D,0x01 };

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
 uint8_t g_layer3_switch0_mac_address_port1[6] = { 0x00,0x11,0x22,0x33,0x44,0x55 };
#endif

#if BSP_FEATURE_ESWM_SUPPORT_L2_L3_FORWARDING
 layer3_switch_l3_filter_t g_layer3_switch0_l3_filter_list[10];
#endif

#define FSP_NOT_DEFINED (1)
#if BSP_FEATURE_ESWM_SUPPORT_CBS
layer3_switch_cbs_cfg_t p_cbs_cfg_list_port0 =
{
    .band_width_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
    .max_burst_num_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
};
layer3_switch_cbs_cfg_t p_cbs_cfg_list_port1 =
{
    .band_width_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
    .max_burst_num_list =
    {
        0, 0,
        0, 0,
        0, 0,
        0, 0
    },
};
#endif

layer3_switch_port_cfg_t g_layer3_switch0_port0_cfg =
{
#if BSP_FEATURE_ESWM_SUPPORT_CBS
    .p_cbs_cfg = &p_cbs_cfg_list_port0,
#else
    .p_cbs_cfg = NULL,
#endif
    .forwarding_to_cpu_enable = true,
    .p_mac_address = g_layer3_switch0_mac_address_port0,
    .p_callback = NULL,
    .p_callback_memory = NULL,
    .p_context = NULL,
};

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
layer3_switch_port_cfg_t g_layer3_switch0_port1_cfg =
{
    .p_cbs_cfg = &p_cbs_cfg_list_port1,
    .forwarding_to_cpu_enable = true,
    .p_mac_address = g_layer3_switch0_mac_address_port1,
    .p_callback = NULL,
    .p_callback_memory = NULL,
    .p_context = NULL,
};
#endif

const layer3_switch_extended_cfg_t g_layer3_switch0_extended_cfg =
{
    .p_ether_phy_instances =
    {
    #if (FSP_NOT_DEFINED != g_rmac_phy0)
        &g_rmac_phy0,
    #else
        NULL,
    #endif
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if (FSP_NOT_DEFINED != FSP_NOT_DEFINED)
        &FSP_NOT_DEFINED,
    #else
        NULL,
    #endif
#endif
    },
    .fowarding_target_port_masks =
    {
        (LAYER3_SWITCH_PORT_BITMASK_PORT2 |  0U),
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        (LAYER3_SWITCH_PORT_BITMASK_PORT2 |  0U),
#endif
        ( 0U),
    },

#if BSP_FEATURE_ESWM_SUPPORT_FRAME_PREEMPTION
    .ipv_queue_preemptable_bitmask =
    {
        ( 0U),
        ( 0U),
    },
    .frame_preemption_fragment_size =
    {
    	LAYER3_SWITCH_PREEMPTABLE_FRAME_FRAGMENT_SIZE_64BYTE,
    	LAYER3_SWITCH_PREEMPTABLE_FRAME_FRAGMENT_SIZE_64BYTE,
    },
#endif
    .p_mac_addresses =
    {
        g_layer3_switch0_mac_address_port0,
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        g_layer3_switch0_mac_address_port1
#endif
    },
    .ipv_queue_depth_list =
    {
        {
            64, 64,
            64, 64,
            64, 64,
            64, 64
        },
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        {
            64, 64,
            64, 64,
            64, 64,
            64, 64
        }
#endif
    },

    .p_port_cfg_list =
    {
        &g_layer3_switch0_port0_cfg,
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
        &g_layer3_switch0_port1_cfg
#endif
    },

#if BSP_FEATURE_ESWM_SUPPORT_L2_L3_FORWARDING
    .l3_filter_list = g_layer3_switch0_l3_filter_list,
    .l3_filter_list_length = 10,
#endif

    .etha_error_irq_port_0 =
    #if defined(VECTOR_NUMBER_ETHER_EAEI0)
    VECTOR_NUMBER_ETHER_EAEI0,
    #else
        FSP_INVALID_VECTOR,
    #endif

    .etha_error_irq_port_1 =
#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    #if defined(VECTOR_NUMBER_ETHER_EAEI1)
    VECTOR_NUMBER_ETHER_EAEI1,
    #else
        FSP_INVALID_VECTOR,
    #endif
#else
        FSP_INVALID_VECTOR,
#endif

    .etha_error_ipl_port_0 = (2),

#if BSP_FEATURE_ETHER_NUM_CHANNELS > 1
    .etha_error_ipl_port_1 = (2),
#endif

    .p_gptp_instance =
#if (FSP_NOT_DEFINED != FSP_NOT_DEFINED)
    &FSP_NOT_DEFINED,
#else
        NULL,
#endif

    .gptp_timer_numbers =
    {
        0,
#if BSP_FEATURE_ESWM_GPTP_TIMER_NUM > 1
        1
#endif
    },
};

#undef FSP_NOT_DEFINED

const ether_switch_cfg_t g_layer3_switch0_cfg =
{
    .channel        = 0,

#if defined(VECTOR_NUMBER_ETHER_GWDI0)
    .irq            = VECTOR_NUMBER_ETHER_GWDI0,
#else
    .irq            = FSP_INVALID_VECTOR,
#endif

    .ipl            = (2),

    .p_callback     = NULL,
    .p_context      = NULL,
    .p_extend       = &g_layer3_switch0_extended_cfg,
};

/* Instance structure to use this module. */
const ether_switch_instance_t g_layer3_switch0 =
{
    .p_ctrl        = &g_layer3_switch0_ctrl,
    .p_cfg         = &g_layer3_switch0_cfg,
    .p_api         = &g_ether_switch_on_layer3_switch
};
rmac_instance_ctrl_t g_ether0_ctrl;
            static rmac_buffer_node_t g_ether0_buffer_node_list[24];

            uint8_t g_ether0_mac_address[6] = { 0x02,0x52,0x58,0x74,0x4D,0x01 };

            layer3_switch_ts_reception_process_descriptor_t g_ether0_ts_descriptor_array0[8];rmac_queue_info_t g_ether0_ts_queue[1] =
 {
{ .queue_cfg={.array_length          = 8,
.p_descriptor_array    = NULL,
.p_ts_descriptor_array = g_ether0_ts_descriptor_array0,
.ports                 = (1 << 0),
.type                  = LAYER3_SWITCH_QUEUE_TYPE_TX,
.write_back_mode       = LAYER3_SWITCH_WRITE_BACK_MODE_FULL,
.descriptor_format     = LAYER3_SWITCH_DISCRIPTOR_FORMTAT_TX_TIMESTAMP,
.rx_timestamp_storage  = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
}},
};
            layer3_switch_descriptor_t           g_ether0_tx_descriptor_array0[3+1];layer3_switch_descriptor_t           g_ether0_tx_descriptor_array1[3+1];rmac_queue_info_t g_ether0_tx_queue_list[2] =
 {
{ .queue_cfg={.array_length       = 3+1,
.p_descriptor_array = g_ether0_tx_descriptor_array0,
.p_ts_descriptor_array = NULL,
.ports              = (1 << 0 ),
.type               = LAYER3_SWITCH_QUEUE_TYPE_TX,
.write_back_mode    = LAYER3_SWITCH_WRITE_BACK_MODE_FULL,
.descriptor_format  = LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
}},
{ .queue_cfg={.array_length       = 3+1,
.p_descriptor_array = g_ether0_tx_descriptor_array1,
.p_ts_descriptor_array = NULL,
.ports              = (1 << 0 ),
.type               = LAYER3_SWITCH_QUEUE_TYPE_TX,
.write_back_mode    = LAYER3_SWITCH_WRITE_BACK_MODE_FULL,
.descriptor_format  = LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
}},
};
            layer3_switch_descriptor_t           g_ether0_rx_descriptor_array0[3+1];layer3_switch_descriptor_t           g_ether0_rx_descriptor_array1[3+1];rmac_queue_info_t g_ether0_rx_queue_list[2] =
 {
{ .queue_cfg={.array_length       = 3+1,
.p_descriptor_array = g_ether0_rx_descriptor_array0,
.p_ts_descriptor_array = NULL,
.ports              = (1 << 0) | (0x0),
.type               = LAYER3_SWITCH_QUEUE_TYPE_RX,
.write_back_mode    = LAYER3_SWITCH_WRITE_BACK_MODE_FULL,
.descriptor_format  = LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
}},
{ .queue_cfg={.array_length       = 3+1,
.p_descriptor_array = g_ether0_rx_descriptor_array1,
.p_ts_descriptor_array = NULL,
.ports              = (1 << 0) | (0x0),
.type               = LAYER3_SWITCH_QUEUE_TYPE_RX,
.write_back_mode    = LAYER3_SWITCH_WRITE_BACK_MODE_FULL,
.descriptor_format  = LAYER3_SWITCH_DISCRIPTOR_FORMTAT_EXTENDED,
#if LAYER3_SWITCH_CFG_GPTP_ENABLE
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_ENABLE,
#else
.rx_timestamp_storage = LAYER3_SWITCH_RX_TIMESTAMP_STORAGE_DISABLE,
#endif
}},
};

            const rmac_extended_cfg_t g_ether0_extended_cfg_t =
            {
                .p_ether_switch      = &g_layer3_switch0,
                .tx_queue_num        = 2,
                .rx_queue_num        = 2,

                .p_ts_queue          = g_ether0_ts_queue,
                .p_tx_queue_list     = g_ether0_tx_queue_list,
                .p_rx_queue_list     = g_ether0_rx_queue_list,
#if defined(VECTOR_NUMBER_ETHER_RMPI0)
                .rmpi_irq                = VECTOR_NUMBER_ETHER_RMPI0,
#else
                .rmpi_irq                = FSP_INVALID_VECTOR,
#endif
                .rmpi_ipl                = (0),
                .p_buffer_node_list      = g_ether0_buffer_node_list,
                .buffer_node_num         = 24,
                .transmission_descriptor_format       = RMAC_TRANSMISSION_DESCRIPTOR_FORMAT_DIRECT,
            };
            uint8_t g_ether0_ether_buffer0[1536];
uint8_t g_ether0_ether_buffer1[1536];
uint8_t g_ether0_ether_buffer2[1536];
uint8_t g_ether0_ether_buffer3[1536];
uint8_t g_ether0_ether_buffer4[1536];
uint8_t g_ether0_ether_buffer5[1536];
uint8_t g_ether0_ether_buffer6[1536];
uint8_t g_ether0_ether_buffer7[1536];
uint8_t g_ether0_ether_buffer8[1536];
uint8_t g_ether0_ether_buffer9[1536];
uint8_t g_ether0_ether_buffer10[1536];
uint8_t g_ether0_ether_buffer11[1536];
uint8_t g_ether0_ether_buffer12[1536];
uint8_t g_ether0_ether_buffer13[1536];
uint8_t g_ether0_ether_buffer14[1536];
uint8_t g_ether0_ether_buffer15[1536];
uint8_t g_ether0_ether_buffer16[1536];
uint8_t g_ether0_ether_buffer17[1536];
uint8_t g_ether0_ether_buffer18[1536];
uint8_t g_ether0_ether_buffer19[1536];
uint8_t g_ether0_ether_buffer20[1536];
uint8_t g_ether0_ether_buffer21[1536];
uint8_t g_ether0_ether_buffer22[1536];
uint8_t g_ether0_ether_buffer23[1536];

            uint8_t *pp_g_ether0_ether_buffers[24] = {
(uint8_t *) &g_ether0_ether_buffer0[0],
(uint8_t *) &g_ether0_ether_buffer1[0],
(uint8_t *) &g_ether0_ether_buffer2[0],
(uint8_t *) &g_ether0_ether_buffer3[0],
(uint8_t *) &g_ether0_ether_buffer4[0],
(uint8_t *) &g_ether0_ether_buffer5[0],
(uint8_t *) &g_ether0_ether_buffer6[0],
(uint8_t *) &g_ether0_ether_buffer7[0],
(uint8_t *) &g_ether0_ether_buffer8[0],
(uint8_t *) &g_ether0_ether_buffer9[0],
(uint8_t *) &g_ether0_ether_buffer10[0],
(uint8_t *) &g_ether0_ether_buffer11[0],
(uint8_t *) &g_ether0_ether_buffer12[0],
(uint8_t *) &g_ether0_ether_buffer13[0],
(uint8_t *) &g_ether0_ether_buffer14[0],
(uint8_t *) &g_ether0_ether_buffer15[0],
(uint8_t *) &g_ether0_ether_buffer16[0],
(uint8_t *) &g_ether0_ether_buffer17[0],
(uint8_t *) &g_ether0_ether_buffer18[0],
(uint8_t *) &g_ether0_ether_buffer19[0],
(uint8_t *) &g_ether0_ether_buffer20[0],
(uint8_t *) &g_ether0_ether_buffer21[0],
(uint8_t *) &g_ether0_ether_buffer22[0],
(uint8_t *) &g_ether0_ether_buffer23[0],
};
            const ether_cfg_t g_ether0_cfg =
            {
                .channel            = 0,
                .zerocopy           = ETHER_ZEROCOPY_DISABLE,
                .multicast          = ETHER_MULTICAST_ENABLE,
                .promiscuous        = ETHER_PROMISCUOUS_DISABLE,
                .flow_control       = ETHER_FLOW_CONTROL_DISABLE,
                .padding            = ETHER_PADDING_DISABLE,
                .padding_offset     = 0,
                .broadcast_filter   = 0,
                .p_mac_address      = g_ether0_mac_address,

                .num_tx_descriptors = 12,
                .num_rx_descriptors = 12,

                .pp_ether_buffers   = pp_g_ether0_ether_buffers,

                .ether_buffer_size  = 1536,

                .irq                = FSP_INVALID_VECTOR,

                .p_callback         = rm_lwip_ether_callback,
                .p_context          = &g_lwip_ether0_instance,
                .p_extend           = &g_ether0_extended_cfg_t,
            };

/* Instance structure to use this module. */
const ether_instance_t g_ether0 =
{
    .p_ctrl        = &g_ether0_ctrl,
    .p_cfg         = &g_ether0_cfg,
    .p_api         = &g_ether_on_rmac,
};
/* RX buffers. */
        LWIP_MEMPOOL_DECLARE(g_lwip_ether0_pbuf,  10, sizeof(rm_lwip_rx_pbuf_t), "RX PBUF pool");
        LWIP_MEMPOOL_DECLARE(g_lwip_ether0_rx_buffers,  10, 1514, "RX buffers pool");
        rm_lwip_ether_ctrl_t g_lwip_ether0_ctrl;

        rm_lwip_ether_cfg_t g_lwip_ether0_cfg =
        {
            .p_ether_instance       = (ether_instance_t *)(&g_ether0),
            .flags                  = NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP |  0U,
            .mtu                    = 1500,
            .link_check_interval    = 100,
            .p_rx_buffers_mempool   = &memp_g_lwip_ether0_rx_buffers,
            .p_rx_pbuf_mempool      = &memp_g_lwip_ether0_pbuf,
            .input_thread_stacksize = 1024,
            .input_thread_priority  = 4,
        };

        rm_lwip_ether_instance_t g_lwip_ether0_instance =
        {
            .p_ctrl = &g_lwip_ether0_ctrl,
            .p_cfg = &g_lwip_ether0_cfg,
        };
ioport_instance_ctrl_t g_ioport_ctrl;
const ioport_instance_t g_ioport =
        {
            .p_api = &g_ioport_on_ioport,
            .p_ctrl = &g_ioport_ctrl,
            .p_cfg = &g_bsp_pin_cfg,
        };
void g_common_init(void) {
}
