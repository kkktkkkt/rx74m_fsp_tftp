/* generated vector header file - do not edit */
        #ifndef VECTOR_DATA_H
        #define VECTOR_DATA_H
        #ifdef __cplusplus
        extern "C" {
        #endif
                /* Number of interrupts allocated */
        #ifndef VECTOR_DATA_IRQ_COUNT
        #define VECTOR_DATA_IRQ_COUNT    (4)
        #endif
        /* ISR prototypes */
        void sci_b_uart_tei_isr(void);
        void sci_b_uart_eri_isr(void);
        void sci_b_uart_rxi_isr(void);
        void sci_b_uart_txi_isr(void);


        /* Vector table allocations */
           #define VECTOR_NUMBER_RSCI12_TEI ((IRQn_Type) (6 << 8U | 105)) /* ID:105-6 GROUPAL1 RSCI12 TEI (Transmit end) */
           #define RSCI12_TEI_IRQn          ((IRQn_Type) (6 << 8U | 105)) /* ID:105-6 GROUPAL1 RSCI12 TEI (Transmit end) */
           #define VECTOR_NUMBER_RSCI12_ERI ((IRQn_Type) (7 << 8U | 105)) /* ID:105-7 GROUPAL1 RSCI12 ERI (Receive error) */
           #define RSCI12_ERI_IRQn          ((IRQn_Type) (7 << 8U | 105)) /* ID:105-7 GROUPAL1 RSCI12 ERI (Receive error) */
        #define VECTOR_NUMBER_RSCI12_RXI ((IRQn_Type) 128) /* ID:X RSCI12 RXI (Receive data full) */
        #define RSCI12_RXI_IRQn          ((IRQn_Type) 128) /* ID:X RSCI12 RXI (Receive data full) */
        #define VECTOR_NUMBER_RSCI12_TXI ((IRQn_Type) 129) /* ID:X RSCI12 TXI (Transmit data empty) */
        #define RSCI12_TXI_IRQn          ((IRQn_Type) 129) /* ID:X RSCI12 TXI (Transmit data empty) */

        #define BSP_CFG_SELECTABLE_IRQ_CONFIGURATION_ENTRY_NUM            (2U)
        #define BSP_CFG_SELECTABLE_IRQ_BX_CONFIGURATION_ENTRY_START (0U)
        #define BSP_CFG_SELECTABLE_IRQ_BX_CONFIGURATION_ENTRY_NUM   (0U)
        #define BSP_CFG_SELECTABLE_IRQ_B_CONFIGURATION_ENTRY_START  (0U)
        #define BSP_CFG_SELECTABLE_IRQ_B_CONFIGURATION_ENTRY_NUM    (0U)
        #define BSP_CFG_SELECTABLE_IRQ_A_CONFIGURATION_ENTRY_START  (0U)
        #define BSP_CFG_SELECTABLE_IRQ_A_CONFIGURATION_ENTRY_NUM  (0U)
        #define BSP_CFG_SELECTABLE_IRQ_SLIXR_CONFIGURATION_ENTRY_START    (0U)
        #define BSP_CFG_SELECTABLE_IRQ_SLIXR_CONFIGURATION_ENTRY_NUM      (16U)
        #define BSP_CFG_SELECTABLE_IRQ_SLIR_CONFIGURATION_ENTRY_START     (0U)
        #define BSP_CFG_SELECTABLE_IRQ_SLIR_CONFIGURATION_ENTRY_NUM       (0U)

		#ifdef __cplusplus
        }
        #endif
        #endif /* VECTOR_DATA_H */
