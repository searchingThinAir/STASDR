/*
 * This file is part of the STA SDK.
 *
 * Copyright (C) 2018 Nuand LLC
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */
/* Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE. */
#ifndef STASDR2_COMMON_H_
#define STASDR2_COMMON_H_

#if !defined(STASDR_NIOS_BUILD) && !defined(STASDR_NIOS_PC_SIMULATION)
#include "log.h"
#endif

#include "stasdr2_common.h"
#include "helpers/version.h"
#include "streaming/sync.h"


/******************************************************************************/
/* Types */
/******************************************************************************/

enum stasdr2_vctcxo_trim_source {
    TRIM_SOURCE_NONE,
    TRIM_SOURCE_TRIM_DAC,
    TRIM_SOURCE_PLL,
    TRIM_SOURCE_AUXDAC
};

enum stasdr2_rfic_command_mode {
    RFIC_COMMAND_HOST, /**< Host-based control */
    RFIC_COMMAND_FPGA, /**< FPGA-based control */
};

struct controller_fns {
    bool (*is_present)(struct stasdr *dev);
    bool (*is_initialized)(struct stasdr *dev);
    bool (*is_standby)(struct stasdr *dev);
    int (*get_init_state)(struct stasdr *dev, stasdr_rfic_init_state *state);

    int (*initialize)(struct stasdr *dev);
    int (*standby)(struct stasdr *dev);
    int (*deinitialize)(struct stasdr *dev);

    int (*enable_module)(struct stasdr *dev, stasdr_channel ch, bool enable);

    int (*get_sample_rate)(struct stasdr *dev,
                           stasdr_channel ch,
                           stasdr_sample_rate *rate);
    int (*set_sample_rate)(struct stasdr *dev,
                           stasdr_channel ch,
                           stasdr_sample_rate rate);

    int (*get_frequency)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_frequency *frequency);
    int (*set_frequency)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_frequency frequency);
    int (*select_band)(struct stasdr *dev,
                       stasdr_channel ch,
                       stasdr_frequency frequency);

    int (*get_bandwidth)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_bandwidth *bandwidth);
    int (*set_bandwidth)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_bandwidth bandwidth,
                         stasdr_bandwidth *actual);

    int (*get_gain_mode)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_gain_mode *mode);
    int (*set_gain_mode)(struct stasdr *dev,
                         stasdr_channel ch,
                         stasdr_gain_mode mode);

    int (*get_gain)(struct stasdr *dev, stasdr_channel ch, int *gain);
    int (*set_gain)(struct stasdr *dev, stasdr_channel ch, int gain);

    int (*get_gain_stage)(struct stasdr *dev,
                          stasdr_channel ch,
                          char const *stage,
                          int *gain);
    int (*set_gain_stage)(struct stasdr *dev,
                          stasdr_channel ch,
                          char const *stage,
                          int gain);

    int (*get_rssi)(struct stasdr *dev,
                    stasdr_channel ch,
                    int *pre_rssi,
                    int *sym_rssi);

    int (*get_filter)(struct stasdr *dev,
                      stasdr_channel ch,
                      stasdr_rfic_rxfir *rxfir,
                      stasdr_rfic_txfir *txfir);
    int (*set_filter)(struct stasdr *dev,
                      stasdr_channel ch,
                      stasdr_rfic_rxfir rxfir,
                      stasdr_rfic_txfir txfir);

    int (*get_txmute)(struct stasdr *dev, stasdr_channel ch, bool *state);
    int (*set_txmute)(struct stasdr *dev, stasdr_channel ch, bool state);

    int (*store_fastlock_profile)(struct stasdr *dev,
                                  stasdr_channel ch,
                                  uint32_t profile);

    int (*save_fastlock_profile)(struct stasdr *dev,
                                 stasdr_channel ch,
                                 uint32_t profile,
                                 uint8_t *values);

    enum stasdr2_rfic_command_mode const command_mode;
};

struct stasdr2_board_data {
    /* Board state */
    enum {
        STATE_UNINITIALIZED,
        STATE_FIRMWARE_LOADED,
        STATE_FPGA_LOADED,
        STATE_INITIALIZED,
    } state;

    /* AD9361 PHY Handle */
    struct ad9361_rf_phy *phy;

    /* RFIC configuration parameters */
    void *rfic_init_params;

    /* Bitmask of capabilities determined by version numbers */
    uint64_t capabilities;

    /* Format currently being used with a module, or -1 if module is not used */
    stasdr_format module_format[NUM_MODULES];

    /* Which mode of operation we use for tuning */
    stasdr_tuning_mode tuning_mode;

    /* Board properties */
    stasdr_fpga_size fpga_size;
    /* Data message size */
    size_t msg_size;

    /* Version information */
    struct stasdr_version fpga_version;
    struct stasdr_version fw_version;
    char fpga_version_str[STASDR_VERSION_STR_MAX + 1];
    char fw_version_str[STASDR_VERSION_STR_MAX + 1];

    /* Synchronous interface handles */
    struct stasdr_sync sync[2];

    /* VCTCXO trim state */
    enum stasdr2_vctcxo_trim_source trim_source;
    uint16_t trimdac_last_value;   /**< saved running value */
    uint16_t trimdac_stored_value; /**< cached value read from SPI flash */

    /* Quick Tune Profile Status */
    uint16_t quick_tune_tx_profile;
    uint16_t quick_tune_rx_profile;

    /* RFIC backend command handling */
    struct controller_fns const *rfic;

    /* RFIC FIR Filter status */
    stasdr_rfic_rxfir rxfir;
    stasdr_rfic_txfir txfir;

    /* If true, RFIC control will be fully de-initialized on close, instead of
     * just put into a standby state. */
    bool rfic_reset_on_close;
};

struct stasdr_rfic_status_register {
    bool rfic_initialized;
    size_t write_queue_length;
};


/******************************************************************************/
/* Externs */
/******************************************************************************/

extern AD9361_InitParam stasdr2_rfic_init_params;
extern AD9361_InitParam stasdr2_rfic_init_params_fastagc_burst;
extern AD9361_RXFIRConfig stasdr2_rfic_rx_fir_config;
extern AD9361_TXFIRConfig stasdr2_rfic_tx_fir_config;
extern AD9361_RXFIRConfig stasdr2_rfic_rx_fir_config_dec2;
extern AD9361_TXFIRConfig stasdr2_rfic_tx_fir_config_int2;
extern AD9361_RXFIRConfig stasdr2_rfic_rx_fir_config_dec4;
extern AD9361_TXFIRConfig stasdr2_rfic_tx_fir_config_int4;
extern const float ina219_r_shunt;


/******************************************************************************/
/* Constants */
/******************************************************************************/

extern char const *stasdr2_state_to_string[4];


/******************************************************************************/
/* Macros */
/******************************************************************************/

/* Macro for logging and returning an error status. This should be used for
 * errors defined in the \ref RETCODES list. */
#define RETURN_ERROR_STATUS(_what, _status)                   \
    do {                                                      \
        log_error("%s: %s failed: %s\n", __FUNCTION__, _what, \
                  stasdr_strerror(_status));                 \
        return _status;                                       \
    } while (0)

/* Macro for converting, logging, and returning libad9361 error codes. */
#define RETURN_ERROR_AD9361(_what, _status)                           \
    do {                                                              \
        RETURN_ERROR_STATUS(_what, errno_ad9361_to_stasdr(_status)); \
    } while (0)

/* Macro for logging and returning ::STASDR_ERR_INVAL */
#define RETURN_INVAL_ARG(_what, _arg, _why)                               \
    do {                                                                  \
        log_error("%s: %s '%s' invalid: %s\n", __FUNCTION__, _what, #_arg, \
                  _why);                                                  \
        return STASDR_ERR_INVAL;                                         \
    } while (0)

#define RETURN_INVAL(_what, _why)                                     \
    do {                                                              \
        log_error("%s: %s invalid: %s\n", __FUNCTION__, _what, _why); \
        return STASDR_ERR_INVAL;                                     \
    } while (0)

/**
 * @brief   Null test for multiple variables
 *
 * @param   ...  The variables to check
 *
 * @return  RETURN_INVAL if any var is null, continues otherwise
 */
#define NULL_CHECK(...) \
    do { \
        void *_ptrs[] = { (void*)__VA_ARGS__ }; \
        const char *_names[] = { #__VA_ARGS__ }; \
        for (size_t _i = 0; _i < sizeof(_ptrs)/sizeof(_ptrs[0]); _i++) { \
            if (NULL == _ptrs[_i]) { \
                RETURN_INVAL(_names[_i], "is null"); \
            } \
        } \
    } while (0)

/**
 * @brief   Null test, with mutex unlock on failure
 *
 * @param   _var  The variable to check
 *
 * @return  RETURN_INVAL if _var is null, continues otherwise
 */
#define NULL_CHECK_LOCKED(_var)             \
    do {                                    \
        NULL_CHECK(dev);                    \
                                            \
        if (NULL == _var) {                 \
            MUTEX_UNLOCK(__lock);           \
            RETURN_INVAL(#_var, "is null"); \
        }                                   \
    } while (0)

/**
 * @brief   Board state check
 *
 * @param   _state  Minimum sufficient board state
 *
 * @return  STASDR_ERR_NOT_INIT if board's state is less than _state, continues
 *          otherwise
 */
#define CHECK_BOARD_STATE(_state)                                         \
    do {                                                                  \
        NULL_CHECK(dev);                                                  \
        NULL_CHECK(dev->board);                                           \
                                                                          \
        struct stasdr2_board_data *_bd = dev->board_data;                \
                                                                          \
        if (_bd->state < _state) {                                        \
            log_error("%s: Board state insufficient for operation "       \
                      "(current \"%s\", requires \"%s\").\n",             \
                      __FUNCTION__, stasdr2_state_to_string[_bd->state], \
                      stasdr2_state_to_string[_state]);                  \
                                                                          \
            return STASDR_ERR_NOT_INIT;                                  \
        }                                                                 \
    } while (0)

/**
 * @brief   Test if board is a stasdr 2
 *
 * @param   _dev  Device handle
 *
 * @return  STASDR_ERR_UNSUPPORTED if board is not a stasdr 2, continues
 *          otherwise
 */
#define CHECK_BOARD_IS_STASDR2(_dev)                                        \
    do {                                                                     \
        NULL_CHECK(_dev);                                                    \
        NULL_CHECK(_dev->board);                                             \
                                                                             \
        if (_dev->board != &stasdr2_board_fns) {                            \
            log_error("%s: Board type \"%s\" not supported\n", __FUNCTION__, \
                      _dev->board->name);                                    \
            return STASDR_ERR_UNSUPPORTED;                                  \
        }                                                                    \
    } while (0)

/**
 * @brief   Call a function and return early if it fails
 *
 * @param   _fn   The function
 *
 * @return  function return value if less than zero; continues otherwise
 */
#define CHECK_STATUS(_fn)                  \
    do {                                   \
        int _s = _fn;                      \
        if (_s < 0) {                      \
            RETURN_ERROR_STATUS(#_fn, _s); \
        }                                  \
    } while (0)

/**
 * @brief   Call a function and goto error if it fails
 *
 * @param   _fn   The function
 *
 * @note    `int status` must be declared in the including scope
 */
#define CHECK_STATUS_GOTO(_fn)                             \
    do {                                                   \
        status = _fn;                                      \
        if (status < 0) {                                  \
            log_error("%s: %i failed: %s\n", #_fn, status, \
                      stasdr_strerror(status));           \
            goto error;                                    \
        }                                                  \
    } while (0)

/**
 * @brief   Call a function and, if it fails, unlock the mutex and return
 *
 * @param   _fn   The function
 *
 * @return  function return value if less than zero; continues otherwise
 */
#define CHECK_STATUS_LOCKED(_fn)           \
    do {                                   \
        int _s = _fn;                      \
        if (_s < 0) {                      \
            MUTEX_UNLOCK(__lock);          \
            RETURN_ERROR_STATUS(#_fn, _s); \
        }                                  \
    } while (0)

/**
 * @brief   Call a function and return early if it fails, with error translation
 *          from AD936x to stasdr return codes
 *
 * @param   _fn   The function
 *
 * @return  function return value if less than zero; continues otherwise
 */
#define CHECK_AD936X(_fn)                  \
    do {                                   \
        int _s = _fn;                      \
        if (_s < 0) {                      \
            RETURN_ERROR_AD9361(#_fn, _s); \
        }                                  \
    } while (0)

/**
 * @brief   Call a function and, if it fails, unlock the mutex and return, with
 *          error translation from AD936x to stasdr return codes
 *
 * @param   _fn   The function
 *
 * @return  function return value if less than zero; continues otherwise
 */
#define CHECK_AD936X_LOCKED(_fn)           \
    do {                                   \
        int _s = _fn;                      \
        if (_s < 0) {                      \
            MUTEX_UNLOCK(__lock);          \
            RETURN_ERROR_AD9361(#_fn, _s); \
        }                                  \
    } while (0)

/**
 * @brief   Execute a command block with a mutex lock
 *
 * @note    Variables declared within the including scope must be declared
 *          one-per-line.
 *
 * @param   _lock    Lock to hold
 * @param   _thing   Block to execute
 */
#define WITH_MUTEX(_lock, _thing) \
    do {                          \
        MUTEX *__lock = _lock;    \
                                  \
        MUTEX_LOCK(__lock);       \
        _thing;                   \
        MUTEX_UNLOCK(__lock);     \
    } while (0)

/**
 * @brief   Execute command block, conditional to _mode
 *
 * @param   _dev     Device handle
 * @param   _mode    Command mode
 * @param   _thing   Block to do if it happens
 */
#define IF_COMMAND_MODE(_dev, _mode, _thing)               \
    do {                                                   \
        NULL_CHECK(_dev);                                  \
        NULL_CHECK(_dev->board_data);                      \
                                                           \
        struct stasdr2_board_data *bd = _dev->board_data; \
                                                           \
        if (bd->rfic->command_mode == _mode) {             \
            _thing;                                        \
        };                                                 \
    } while (0)


/******************************************************************************/
/* Functions */
/******************************************************************************/

/**
 * Perform the neccessary device configuration for the specified format
 * (e.g., enabling/disabling timestamp support), first checking that the
 * requested format would not conflict with the other stream direction.
 *
 * @param           dev     Device handle
 * @param[in]       dir     Direction that is currently being configured
 * @param[in]       format  Format the channel is being configured for
 *
 * @return 0 on success, STASDR_ERR_* on failure
 */
int perform_format_config(struct stasdr *dev,
                          stasdr_direction dir,
                          stasdr_format format);

/**
 * Deconfigure and update any state pertaining what a format that a stream
 * direction is no longer using.
 *
 * @param       dev     Device handle
 * @param[in]   dir     Direction that is currently being deconfigured
 *
 * @return 0 on success, STASDR_ERR_* on failure
 */
int perform_format_deconfig(struct stasdr *dev, stasdr_direction dir);

bool is_valid_fpga_size(struct stasdr *dev,
                        stasdr_fpga_size fpga,
                        size_t len);

bool is_valid_fw_size(size_t len);

stasdr_tuning_mode default_tuning_mode(struct stasdr *dev);

bool check_total_sample_rate(struct stasdr *dev);

bool does_rffe_dir_have_enabled_ch(uint32_t reg, stasdr_direction dir);

int get_gain_offset(struct stasdr *dev, stasdr_channel ch, float *offset);

#endif  // STASDR2_COMMON_H_
