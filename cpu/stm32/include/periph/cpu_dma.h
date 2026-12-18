/*
 * SPDX-FileCopyrightText: 2016 Freie Universität Berlin
 * SPDX-FileCopyrightText: 2017 OTA keys S.A.
 * SPDX-License-Identifier: LGPL-2.1-only
 */

#pragma once

/**
 * @ingroup         cpu_stm32
 * @{
 *
 * @file
 * @brief           DMA CPU specific definitions for the STM32 family
 *
 * @author          Hauke Petersen <hauke.petersen@fu-berlin.de>
 * @author          Vincent Dupont <vincent@otakeys.com>
 * @author          Joshua DeWeese <jdeweese@primecontrols.com>
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief   DMA configuration
 */
typedef struct {
    /** DMA stream on stm32f2/4/7, channel on others
     * STM32F2/4/7:
     *  - 0: DMA1 / Stream0
     *  - 1: DMA1 / Stream1
     *  - ...
     *  - 7: DMA1 / Stream7
     *  - 8: DAM2 / Stream0
     *  - ...
     *  - 15: DMA2 / Stream7
     * STM32F0/1/3/L0/1/4:
     *  - 0: DMA1 / Channel1
     *  - ...
     *  - 4: DMA1 / Channel5
     *  - ...
     *  - 6: DMA1 / Channel7
     *  - 7: Reserved
     *  - 8: DMA2 / Channel1
     *  - ...
     *  - 12: DMA2 / Channel5
     *  - ...
     *  - 14: DMA2 / Channel7
     */
    int stream;
} dma_conf_t;

/**
 * @brief   DMA type
 */
typedef unsigned dma_t;

/**
 * @brief   DMA modes
 */
typedef enum {
    DMA_PERIPH_TO_MEM = 0,     /**< Peripheral to memory */
    DMA_MEM_TO_PERIPH = 1,     /**< Memory to peripheral */
    DMA_MEM_TO_MEM = 2,        /**< Memory to memory */
} dma_mode_t;

/**
 * @brief   Burst Transfer modes for F2/F4/F7
 */
typedef enum {
    DMA_BURST_SINGLE = 0,   /**< single transfer */
    DMA_BURST_INCR4 = 1,    /**< incremental burst of 4 beats */
    DMA_BURST_INCR8 = 2,    /**< incremental burst of 8 beats */
    DMA_BURST_INCR16 = 3,   /**< incremental burst of 16 beats */
} dma_burst_t;

/**
 * @brief   Threshold selection in FIFO mode for F2/F4F7
 */
typedef enum {
    DMA_FIFO_FULL_1_4 = 0,  /**< 1/4 full FIFO */
    DMA_FIFO_FULL_1_2 = 1,  /**< 1/2 full FIFO */
    DMA_FIFO_FULL_3_4 = 2,  /**< 3/4 full FIFO */
    DMA_FIFO_FULL = 3,      /**< Full FIFO */
} dma_fifo_thresh_t;

/**
 * @brief   Signature of event callback functions triggered from interrupts
 *
 * @param[in] arg       optional context for the callback
 */
typedef void (*dma_cb_t)(void *arg);

/**
 * @brief   DMA channel/trigger configuration for DMA peripherals without
 *          channel/trigger filtering such as the stm32f1 and stm32f3.
 */
#define DMA_CHAN_CONFIG_UNSUPPORTED  (UINT8_MAX)

/**
 * @name    DMA Increment modes
 * @{
 */
#define DMA_INC_SRC_ADDR  (0x04)    /**< DMA increment source address */
#define DMA_INC_DST_ADDR  (0x08)    /**< DMA increment destination address */
#define DMA_INC_BOTH_ADDR (DMA_INC_SRC_ADDR | DMA_INC_DST_ADDR) /**< DMA increment source + destination address */
/** @} */

/**
 * @name    DMA data width
 * @{
 */
#define DMA_DATA_WIDTH_BYTE      (0x00) /**< Byte width */
#define DMA_DATA_WIDTH_HALF_WORD (0x01) /**< Half word width (2 bytes)*/
#define DMA_DATA_WIDTH_WORD      (0x02) /**< Word width (4 bytes)*/
/** @} */

#ifdef MODULE_PERIPH_DMA
/**
 * @brief   DMA stream not defined
 */
#define DMA_STREAM_UNDEF (UINT_MAX)

/**
 * @brief   Initialize DMA
 */
void dma_init(void);

/**
 * @brief   Execute a DMA transfer
 *
 * This function blocks until the transfer is completed. This is a convenience
 * function which configure, start, wait and stop a DMA transfer.
 *
 * @param[in]  dma     logical DMA stream
 * @param[in]  chan    DMA channel (on stm32f2/4/7, CxS or unused on others)
 * @param[in]  src     source buffer
 * @param[out] dst     destination buffer
 * @param[in]  len     number of transfers to perform
 * @param[in]  mode    DMA mode
 * @param[in]  flags   DMA configuration
 *
 * @return < 0 on error, the number of transferred bytes otherwise
 */
int dma_transfer(dma_t dma, int chan, const volatile void *src, volatile void *dst, size_t len,
                 dma_mode_t mode, uint8_t flags);

/**
 * @brief   Acquire a DMA stream
 *
 * @param[in] dma     logical DMA stream
 */
void dma_acquire(dma_t dma);

/**
 * @brief   Release a DMA stream
 *
 * @param[in] dma     logical DMA stream
 */
void dma_release(dma_t dma);

/**
 * @brief   Start a DMA transfer on a stream
 *
 * Start a DMA transfer on a given stream. The stream must be configured first
 * by a @p dma_configure call.
 *
 * @param[in] dma     logical DMA stream
 */
void dma_start(dma_t dma);

/**
 * @brief   Suspend a DMA transfer on a stream
 *
 * @param[in] dma     logical DMA stream
 *
 * @return the remaining number of transfers to perform
 */
uint16_t dma_suspend(dma_t dma);

/**
 * @brief   Resume a suspended DMA transfer on a stream
 *
 * @param[in] dma         logical DMA stream
 * @param[in] remaining   the remaining number of transfers to perform
 */
void dma_resume(dma_t dma, uint16_t remaining);

/**
 * @brief   Stop a DMA transfer on a stream
 *
 * @param[in] dma     logical DMA stream
 */
void dma_stop(dma_t dma);

/**
 * @brief   Configure a DMA stream for a new transfer
 *
 * @param[in]  dma     logical DMA stream
 * @param[in]  chan    DMA channel (on stm32f2/4/7, CxS or unused on others)
 * @param[in]  src     source buffer
 * @param[out] dst     destination buffer
 * @param[in]  len     number of transfers to perform
 * @param[in]  mode    DMA mode
 * @param[in]  flags   DMA configuration
 * @param[in]  cb      Callback, called from interrupt context when a transfer
 *                     is complete, may be NULL
 * @param[in]  ctx     Context passed to the callback (optional)
 *
 * @return < 0 on error, 0 on success
 */
int dma_configure(dma_t dma, int chan, const volatile void *src, volatile void *dst, size_t len,
                  dma_mode_t mode, uint8_t flags, dma_cb_t cb, void *ctx);

/**
 * @brief   Low level initial DMA stream configuration
 *
 * This function is supposed to be used together with @ref dma_prepare. This
 * function sets up the one-time configuration of a stream and @ref dma_prepare
 * configures the per-transfer registers.
 *
 * @param[in]   dma         Logical DMA stream
 * @param[in]   chan        DMA channel (on stm32f2/4/7, CxS or unused on others)
 * @param[in]   periph_addr Peripheral register address
 * @param[in]   mode        DMA direction mode
 * @param[in]   width       DMA transfer width (one of DMA_DATA_WIDTH_*)
 * @param[in]   inc_periph  Increment peripheral address after read/write
 * @param[in]   cb          Callback, called from interrupt context when a
 *                          transfer is complete, may be NULL
 * @param[in]   ctx         Context passed to the callback (optional)
 */
void dma_setup(dma_t dma, int chan, void *periph_addr, dma_mode_t mode,
               uint8_t width, bool inc_periph, dma_cb_t cb, void *ctx);

/**
 * @brief   Low level extended initial DMA stream configuration for F2/F4/F7
 *
 * The function configures additional features of the DMA stream for F2/F4/F7.
 * It is supposed to be used after @ref dma_setup and before @ref dma_prepare.
 *
 * @note This function is only implemented for F2/F4/F7. For other families
 *       it is only a dummy. It is not used by @ref dma_configure or the
 *       convenience function @ref dma_transfer.
 *
 * @warn The combination of FIFO threshold and the memory burst transfer
 *       has to be valid.
 *
 * @param[in]   dma         Logical DMA stream
 * @param[in]   pburst      Peripeheral burst transfer configuration
 * @param[in]   mburst      Memory burst transfer configuration
 * @param[in]   fifo        FIFO mode enable
 * @param[in]   thresh      FIFO threshold
 * @param[in]   pfctrl      Peripheral used as flow controller
 */
void dma_setup_ext(dma_t dma, dma_burst_t pburst, dma_burst_t mburst,
                   bool fifo, dma_fifo_thresh_t thresh, bool pfctrl);

/**
 * @brief   Low level DMA transfer configuration
 *
 * @param[in]   dma         Logical DMA stream
 * @param[in]   mem         Memory address
 * @param[in]   len         Number of transfers to perform
 * @param[in]   incr_mem    Increment the memory address (by the transfer width) after read/write
 */
void dma_prepare(dma_t dma, void *mem, size_t len, bool incr_mem);

/**
 * @brief   Update the DMA callback context
 *
 * @param[in]   dma         Logical DMA stream
 * @param[in]   ctx         Context passed to the callback
 */
void dma_set_cb_arg(dma_t dma, void *ctx);

/**
 * @brief   Enable circular DMA mode
 *
 * In circular mode the transfer restarts automatically at the end of the buffer
 * and the callback triggers twice per buffer cycle, once when the first half of
 * the buffer is full and once when the whole buffer is full.
 *
 * @note The stream must be stopped before enabling circular mode and it cannot
 *       be used with memory-to-memory transfers. Call this after @ref dma_setup
 *       or @ref dma_configure, as both disable circular mode again.
 *
 * @param[in] dma     Logical DMA stream
 */
void dma_enable_loop(dma_t dma);

/**
 * @brief   Disable circular DMA mode
 *
 * @note The stream must be stopped before disabling circular mode.
 *
 * @param[in] dma     Logical DMA stream
 */
void dma_disable_loop(dma_t dma);

/**
 * @brief   Get the remaining number of data items to transfer
 *
 * @note In circular mode, a value greater than half the buffer length means
 *       the second half is complete, otherwise the first half is complete.
 *
 * @param[in] dma     Logical DMA stream
 *
 * @return  remaining number of data items in the current buffer cycle
 */
uint16_t dma_get_remaining(dma_t dma);

#endif /* MODULE_PERIPH_DMA */

#ifdef __cplusplus
}
#endif

/** @} */
