# Modified by Searching Thin Air Ltd. on 2026-12-04 for the STA SDK. See NOTICE.
# Generated from libstasdr.h by import_header.py

header = """
  struct stasdr;
  typedef enum
  {
    STASDR_BACKEND_ANY,
    STASDR_BACKEND_LINUX,
    STASDR_BACKEND_LIBUSB,
    STASDR_BACKEND_CYPRESS,
    STASDR_BACKEND_DUMMY = 100
  } stasdr_backend;
  struct stasdr_devinfo
  {
    stasdr_backend backend;
    char serial[33];
    uint8_t usb_bus;
    uint8_t usb_addr;
    unsigned int instance;
    char manufacturer[33];
    char product[33];
  };
  struct stasdr_backendinfo
  {
    int handle_count;
    void *handle;
    int lock_count;
    void *lock;
  };
  int stasdr_open(struct stasdr **device, const char
    *device_identifier);
  void stasdr_close(struct stasdr *device);
  int stasdr_open_with_devinfo(struct stasdr **device, struct
    stasdr_devinfo *devinfo);
  int stasdr_get_device_list(struct stasdr_devinfo **devices);
  void stasdr_free_device_list(struct stasdr_devinfo *devices);
  void stasdr_init_devinfo(struct stasdr_devinfo *info);
  int stasdr_get_devinfo(struct stasdr *dev, struct stasdr_devinfo
    *info);
  int stasdr_get_backendinfo(struct stasdr *dev, struct
    stasdr_backendinfo *info);
  int stasdr_get_devinfo_from_str(const char *devstr, struct
    stasdr_devinfo *info);
  bool stasdr_devinfo_matches(const struct stasdr_devinfo *a, const
    struct stasdr_devinfo *b);
  bool stasdr_devstr_matches(const char *dev_str, struct
    stasdr_devinfo *info);
  const char *stasdr_backend_str(stasdr_backend backend);
  void stasdr_set_usb_reset_on_open(bool enabled);
  struct stasdr_range
  {
    int64_t min;
    int64_t max;
    int64_t step;
    float scale;
  };
  struct stasdr_serial
  {
    char serial[33];
  };
  struct stasdr_version
  {
    uint16_t major;
    uint16_t minor;
    uint16_t patch;
    const char *describe;
  };
  typedef enum
  {
    STASDR_FPGA_UNKNOWN = 0,
    STASDR_FPGA_40KLE = 40,
    STASDR_FPGA_115KLE = 115,
    STASDR_FPGA_A4 = 49,
    STASDR_FPGA_A5 = 77,
    STASDR_FPGA_A9 = 301
  } stasdr_fpga_size;
  typedef enum
  {
    STASDR_DEVICE_SPEED_UNKNOWN,
    STASDR_DEVICE_SPEED_HIGH,
    STASDR_DEVICE_SPEED_SUPER
  } stasdr_dev_speed;
  typedef enum
  {
    STASDR_FPGA_SOURCE_UNKNOWN = 0,
    STASDR_FPGA_SOURCE_FLASH = 1,
    STASDR_FPGA_SOURCE_HOST = 2
  } stasdr_fpga_source;
  int stasdr_get_serial(struct stasdr *dev, char *serial);
  int stasdr_get_serial_struct(struct stasdr *dev, struct
    stasdr_serial *serial);
  int stasdr_get_fpga_size(struct stasdr *dev, stasdr_fpga_size
    *size);
  int stasdr_get_fpga_bytes(struct stasdr *dev, size_t *size);
  int stasdr_get_flash_size(struct stasdr *dev, uint32_t *size, bool
    *is_guess);
  int stasdr_fw_version(struct stasdr *dev, struct stasdr_version
    *version);
  int stasdr_is_fpga_configured(struct stasdr *dev);
  int stasdr_fpga_version(struct stasdr *dev, struct stasdr_version
    *version);
  int stasdr_get_fpga_source(struct stasdr *dev, stasdr_fpga_source
    *source);
  stasdr_dev_speed stasdr_device_speed(struct stasdr *dev);
  const char *stasdr_get_board_name(struct stasdr *dev);
  typedef int stasdr_channel;
  typedef stasdr_channel stasdr_module;
  typedef enum
  {
    STASDR_RX = 0,
    STASDR_TX = 1
  } stasdr_direction;
  typedef enum
  {
    STASDR_RX_X1 = 0,
    STASDR_TX_X1 = 1,
    STASDR_RX_X2 = 2,
    STASDR_TX_X2 = 3
  } stasdr_channel_layout;
  size_t stasdr_get_channel_count(struct stasdr *dev,
    stasdr_direction dir);
  typedef int stasdr_gain;
  typedef enum
  {
    STASDR_GAIN_DEFAULT,
    STASDR_GAIN_MGC,
    STASDR_GAIN_FASTATTACK_AGC,
    STASDR_GAIN_SLOWATTACK_AGC,
    STASDR_GAIN_HYBRID_AGC
  } stasdr_gain_mode;
  struct stasdr_gain_modes
  {
    const char *name;
    stasdr_gain_mode mode;
  };
  int stasdr_set_gain(struct stasdr *dev, stasdr_channel ch,
    stasdr_gain gain);
  int stasdr_get_gain(struct stasdr *dev, stasdr_channel ch,
    stasdr_gain *gain);
  int stasdr_set_gain_mode(struct stasdr *dev, stasdr_channel ch,
    stasdr_gain_mode mode);
  int stasdr_get_gain_mode(struct stasdr *dev, stasdr_channel ch,
    stasdr_gain_mode *mode);
  int stasdr_get_gain_modes(struct stasdr *dev, stasdr_channel ch,
    const struct stasdr_gain_modes **modes);
  int stasdr_get_gain_range(struct stasdr *dev, stasdr_channel ch,
    const struct stasdr_range **range);
  int stasdr_set_gain_stage(struct stasdr *dev, stasdr_channel ch,
    const char *stage, stasdr_gain gain);
  int stasdr_get_gain_stage(struct stasdr *dev, stasdr_channel ch,
    const char *stage, stasdr_gain *gain);
  int stasdr_get_gain_stage_range(struct stasdr *dev, stasdr_channel
    ch, const char *stage, const struct stasdr_range **range);
  int stasdr_get_gain_stages(struct stasdr *dev, stasdr_channel ch,
    const char **stages, size_t count);
  typedef unsigned int stasdr_sample_rate;
  struct stasdr_rational_rate
  {
    uint64_t integer;
    uint64_t num;
    uint64_t den;
  };
  int stasdr_set_sample_rate(struct stasdr *dev, stasdr_channel ch,
    stasdr_sample_rate rate, stasdr_sample_rate *actual);
  int stasdr_set_rational_sample_rate(struct stasdr *dev,
    stasdr_channel ch, struct stasdr_rational_rate *rate, struct
    stasdr_rational_rate *actual);
  int stasdr_get_sample_rate(struct stasdr *dev, stasdr_channel ch,
    stasdr_sample_rate *rate);
  int stasdr_get_sample_rate_range(struct stasdr *dev, stasdr_channel
    ch, const struct stasdr_range **range);
  int stasdr_get_rational_sample_rate(struct stasdr *dev,
    stasdr_channel ch, struct stasdr_rational_rate *rate);
  typedef unsigned int stasdr_bandwidth;
  int stasdr_set_bandwidth(struct stasdr *dev, stasdr_channel ch,
    stasdr_bandwidth bandwidth, stasdr_bandwidth *actual);
  int stasdr_get_bandwidth(struct stasdr *dev, stasdr_channel ch,
    stasdr_bandwidth *bandwidth);
  int stasdr_get_bandwidth_range(struct stasdr *dev, stasdr_channel
    ch, const struct stasdr_range **range);
  typedef uint64_t stasdr_frequency;
  int stasdr_select_band(struct stasdr *dev, stasdr_channel ch,
    stasdr_frequency frequency);
  int stasdr_set_frequency(struct stasdr *dev, stasdr_channel ch,
    stasdr_frequency frequency);
  int stasdr_get_frequency(struct stasdr *dev, stasdr_channel ch,
    stasdr_frequency *frequency);
  int stasdr_get_frequency_range(struct stasdr *dev, stasdr_channel
    ch, const struct stasdr_range **range);
  typedef enum
  {
    STASDR_LB_NONE = 0,
    STASDR_LB_FIRMWARE,
    STASDR_LB_BB_TXLPF_RXVGA2,
    STASDR_LB_BB_TXVGA1_RXVGA2,
    STASDR_LB_BB_TXLPF_RXLPF,
    STASDR_LB_BB_TXVGA1_RXLPF,
    STASDR_LB_RF_LNA1,
    STASDR_LB_RF_LNA2,
    STASDR_LB_RF_LNA3,
    STASDR_LB_RFIC_BIST
  } stasdr_loopback;
  struct stasdr_loopback_modes
  {
    const char *name;
    stasdr_loopback mode;
  };
  int stasdr_get_loopback_modes(struct stasdr *dev, const struct
    stasdr_loopback_modes **modes);
  bool stasdr_is_loopback_mode_supported(struct stasdr *dev,
    stasdr_loopback mode);
  int stasdr_set_loopback(struct stasdr *dev, stasdr_loopback lb);
  int stasdr_get_loopback(struct stasdr *dev, stasdr_loopback *lb);
  typedef enum
  {
    STASDR_TRIGGER_ROLE_INVALID = -1,
    STASDR_TRIGGER_ROLE_DISABLED,
    STASDR_TRIGGER_ROLE_MASTER,
    STASDR_TRIGGER_ROLE_SLAVE
  } stasdr_trigger_role;
  typedef enum
  {
    STASDR_TRIGGER_INVALID = -1,
    STASDR_TRIGGER_J71_4,
    STASDR_TRIGGER_J51_1,
    STASDR_TRIGGER_MINI_EXP_1,
    STASDR_TRIGGER_USER_0 = 128,
    STASDR_TRIGGER_USER_1,
    STASDR_TRIGGER_USER_2,
    STASDR_TRIGGER_USER_3,
    STASDR_TRIGGER_USER_4,
    STASDR_TRIGGER_USER_5,
    STASDR_TRIGGER_USER_6,
    STASDR_TRIGGER_USER_7
  } stasdr_trigger_signal;
  struct stasdr_trigger
  {
    stasdr_channel channel;
    stasdr_trigger_role role;
    stasdr_trigger_signal signal;
    uint64_t options;
  };
  int stasdr_trigger_init(struct stasdr *dev, stasdr_channel ch,
    stasdr_trigger_signal signal, struct stasdr_trigger *trigger);
  int stasdr_trigger_arm(struct stasdr *dev, const struct
    stasdr_trigger *trigger, bool arm, uint64_t resv1, uint64_t resv2);
  int stasdr_trigger_fire(struct stasdr *dev, const struct
    stasdr_trigger *trigger);
  int stasdr_trigger_state(struct stasdr *dev, const struct
    stasdr_trigger *trigger, bool *is_armed, bool *has_fired, bool
    *fire_requested, uint64_t *resv1, uint64_t *resv2);
  typedef enum
  {
    STASDR_RX_MUX_INVALID = -1,
    STASDR_RX_MUX_BASEBAND = 0x0,
    STASDR_RX_MUX_12BIT_COUNTER = 0x1,
    STASDR_RX_MUX_32BIT_COUNTER = 0x2,
    STASDR_RX_MUX_DIGITAL_LOOPBACK = 0x4
  } stasdr_rx_mux;
  int stasdr_set_rx_mux(struct stasdr *dev, stasdr_rx_mux mux);
  int stasdr_get_rx_mux(struct stasdr *dev, stasdr_rx_mux *mode);
  typedef uint64_t stasdr_timestamp;
  struct stasdr_quick_tune
  {
    union
    {
      struct
      {
        uint8_t freqsel;
        uint8_t vcocap;
        uint16_t nint;
        uint32_t nfrac;
        uint8_t flags;
        uint8_t xb_gpio;
      };
      struct
      {
        uint16_t nios_profile;
        uint8_t rffe_profile;
        uint8_t port;
        uint8_t spdt;
      };
    };
  };
  int stasdr_schedule_retune(struct stasdr *dev, stasdr_channel ch,
    stasdr_timestamp timestamp, stasdr_frequency frequency, struct
    stasdr_quick_tune *quick_tune);
  int stasdr_cancel_scheduled_retunes(struct stasdr *dev,
    stasdr_channel ch);
  int stasdr_get_quick_tune(struct stasdr *dev, stasdr_channel ch,
    struct stasdr_quick_tune *quick_tune);
  typedef int16_t stasdr_correction_value;
  typedef enum
  {
    STASDR_CORR_DCOFF_I,
    STASDR_CORR_DCOFF_Q,
    STASDR_CORR_PHASE,
    STASDR_CORR_GAIN
  } stasdr_correction;
  int stasdr_set_correction(struct stasdr *dev, stasdr_channel ch,
    stasdr_correction corr, stasdr_correction_value value);
  int stasdr_get_correction(struct stasdr *dev, stasdr_channel ch,
    stasdr_correction corr, stasdr_correction_value *value);
  typedef enum
  {
    STASDR_FORMAT_SC16_Q11,
    STASDR_FORMAT_SC16_Q11_META,
    STASDR_FORMAT_PACKET_META,
    STASDR_FORMAT_SC8_Q7,
    STASDR_FORMAT_SC8_Q7_META
  } stasdr_format;
  struct stasdr_metadata
  {
    stasdr_timestamp timestamp;
    uint32_t flags;
    uint32_t status;
    unsigned int actual_count;
    uint8_t reserved[32];
  };
  int stasdr_interleave_stream_buffer(stasdr_channel_layout layout,
    stasdr_format format, unsigned int buffer_size, void *samples);
  int stasdr_deinterleave_stream_buffer(stasdr_channel_layout layout,
    stasdr_format format, unsigned int buffer_size, void *samples);
  int stasdr_enable_module(struct stasdr *dev, stasdr_channel ch,
    bool enable);
  int stasdr_get_timestamp(struct stasdr *dev, stasdr_direction dir,
    stasdr_timestamp *timestamp);
  int stasdr_sync_config(struct stasdr *dev, stasdr_channel_layout
    layout, stasdr_format format, unsigned int num_buffers, unsigned int
    buffer_size, unsigned int num_transfers, unsigned int stream_timeout);
  int stasdr_sync_tx(struct stasdr *dev, const void *samples, unsigned
    int num_samples, struct stasdr_metadata *metadata, unsigned int
    timeout_ms);
  int stasdr_sync_rx(struct stasdr *dev, void *samples, unsigned int
    num_samples, struct stasdr_metadata *metadata, unsigned int
    timeout_ms);
  struct stasdr_stream;
  typedef void *(*stasdr_stream_cb)(struct stasdr *dev, struct
    stasdr_stream *stream, struct stasdr_metadata *meta, void *samples,
    size_t num_samples, void *user_data);
  int stasdr_init_stream(struct stasdr_stream **stream, struct stasdr
    *dev, stasdr_stream_cb callback, void ***buffers, size_t num_buffers,
    stasdr_format format, size_t samples_per_buffer, size_t
    num_transfers, void *user_data);
  int stasdr_stream(struct stasdr_stream *stream,
    stasdr_channel_layout layout);
  int stasdr_submit_stream_buffer(struct stasdr_stream *stream, void
    *buffer, unsigned int timeout_ms);
  int stasdr_submit_stream_buffer_nb(struct stasdr_stream *stream,
    void *buffer);
  void stasdr_deinit_stream(struct stasdr_stream *stream);
  int stasdr_set_stream_timeout(struct stasdr *dev, stasdr_direction
    dir, unsigned int timeout);
  int stasdr_get_stream_timeout(struct stasdr *dev, stasdr_direction
    dir, unsigned int *timeout);
  int stasdr_flash_firmware(struct stasdr *dev, const char *firmware);
  int stasdr_load_fpga(struct stasdr *dev, const char *fpga);
  int stasdr_flash_fpga(struct stasdr *dev, const char *fpga_image);
  int stasdr_erase_stored_fpga(struct stasdr *dev);
  int stasdr_device_reset(struct stasdr *dev);
  int stasdr_get_fw_log(struct stasdr *dev, const char *filename);
  int stasdr_jump_to_bootloader(struct stasdr *dev);
  int stasdr_get_bootloader_list(struct stasdr_devinfo **list);
  int stasdr_load_fw_from_bootloader(const char *device_identifier,
    stasdr_backend backend, uint8_t bus, uint8_t addr, const char *file);
  typedef enum
  {
    STASDR_IMAGE_TYPE_INVALID = -1,
    STASDR_IMAGE_TYPE_RAW,
    STASDR_IMAGE_TYPE_FIRMWARE,
    STASDR_IMAGE_TYPE_FPGA_40KLE,
    STASDR_IMAGE_TYPE_FPGA_115KLE,
    STASDR_IMAGE_TYPE_FPGA_A4,
    STASDR_IMAGE_TYPE_FPGA_A9,
    STASDR_IMAGE_TYPE_CALIBRATION,
    STASDR_IMAGE_TYPE_RX_DC_CAL,
    STASDR_IMAGE_TYPE_TX_DC_CAL,
    STASDR_IMAGE_TYPE_RX_IQ_CAL,
    STASDR_IMAGE_TYPE_TX_IQ_CAL,
    STASDR_IMAGE_TYPE_FPGA_A5
  } stasdr_image_type;
  struct stasdr_image
  {
    char magic[8]; /* Original: char magic[7 + 1]; */
    uint8_t checksum[32];
    struct stasdr_version version;
    uint64_t timestamp;
    char serial[34]; /* Original: char serial[33 + 1]; */
    char reserved[128];
    stasdr_image_type type;
    uint32_t address;
    uint32_t length;
    uint8_t *data;
  };
  struct stasdr_image *stasdr_alloc_image(struct stasdr *dev,
    stasdr_image_type type, uint32_t address, uint32_t length);
  struct stasdr_image *stasdr_alloc_cal_image(struct stasdr *dev,
    stasdr_fpga_size fpga_size, uint16_t vctcxo_trim);
  void stasdr_free_image(struct stasdr_image *image);
  int stasdr_image_write(struct stasdr *dev, struct stasdr_image
    *image, const char *file);
  int stasdr_image_read(struct stasdr_image *image, const char *file);
  typedef enum
  {
    STASDR_VCTCXO_TAMER_INVALID = -1,
    STASDR_VCTCXO_TAMER_DISABLED = 0,
    STASDR_VCTCXO_TAMER_1_PPS = 1,
    STASDR_VCTCXO_TAMER_10_MHZ = 2
  } stasdr_vctcxo_tamer_mode;
  int stasdr_set_vctcxo_tamer_mode(struct stasdr *dev,
    stasdr_vctcxo_tamer_mode mode);
  int stasdr_get_vctcxo_tamer_mode(struct stasdr *dev,
    stasdr_vctcxo_tamer_mode *mode);
  int stasdr_get_vctcxo_trim(struct stasdr *dev, uint16_t *trim);
  int stasdr_trim_dac_write(struct stasdr *dev, uint16_t val);
  int stasdr_trim_dac_read(struct stasdr *dev, uint16_t *val);
  typedef enum
  {
    STASDR_TUNING_MODE_INVALID = -1,
    STASDR_TUNING_MODE_HOST,
    STASDR_TUNING_MODE_FPGA
  } stasdr_tuning_mode;
  int stasdr_set_tuning_mode(struct stasdr *dev, stasdr_tuning_mode
    mode);
  int stasdr_get_tuning_mode(struct stasdr *dev, stasdr_tuning_mode
    *mode);
  int stasdr_read_trigger(struct stasdr *dev, stasdr_channel ch,
    stasdr_trigger_signal signal, uint8_t *val);
  int stasdr_write_trigger(struct stasdr *dev, stasdr_channel ch,
    stasdr_trigger_signal signal, uint8_t val);
  int stasdr_wishbone_master_read(struct stasdr *dev, uint32_t addr,
    uint32_t *data);
  int stasdr_wishbone_master_write(struct stasdr *dev, uint32_t addr,
    uint32_t val);
  int stasdr_config_gpio_read(struct stasdr *dev, uint32_t *val);
  int stasdr_config_gpio_write(struct stasdr *dev, uint32_t val);
  int stasdr_erase_flash(struct stasdr *dev, uint32_t erase_block,
    uint32_t count);
  int stasdr_erase_flash_bytes(struct stasdr *dev, uint32_t address,
    uint32_t length);
  int stasdr_read_flash(struct stasdr *dev, uint8_t *buf, uint32_t
    page, uint32_t count);
  int stasdr_read_flash_bytes(struct stasdr *dev, uint8_t *buf,
    uint32_t address, uint32_t bytes);
  int stasdr_write_flash(struct stasdr *dev, const uint8_t *buf,
    uint32_t page, uint32_t count);
  int stasdr_write_flash_bytes(struct stasdr *dev, const uint8_t *buf,
    uint32_t address, uint32_t length);
  int stasdr_lock_otp(struct stasdr *dev);
  int stasdr_read_otp(struct stasdr *dev, uint8_t *buf);
  int stasdr_write_otp(struct stasdr *dev, uint8_t *buf);
  int stasdr_set_rf_port(struct stasdr *dev, stasdr_channel ch, const
    char *port);
  int stasdr_get_rf_port(struct stasdr *dev, stasdr_channel ch, const
    char **port);
  int stasdr_get_rf_ports(struct stasdr *dev, stasdr_channel ch,
    const char **ports, unsigned int count);
  typedef enum
  {
    STASDR_FEATURE_DEFAULT = 0,
    STASDR_FEATURE_OVERSAMPLE
  } stasdr_feature;
  int stasdr_enable_feature(struct stasdr *dev, stasdr_feature
    feature, bool enable);
  int stasdr_get_feature(struct stasdr *dev, stasdr_feature
    *feature);
  typedef enum
  {
    STASDR_XB_NONE = 0,
    STASDR_XB_100,
    STASDR_XB_200,
    STASDR_XB_300
  } stasdr_xb;
  int stasdr_expansion_attach(struct stasdr *dev, stasdr_xb xb);
  int stasdr_expansion_get_attached(struct stasdr *dev, stasdr_xb
    *xb);
  typedef enum
  {
    STASDR_LOG_LEVEL_VERBOSE,
    STASDR_LOG_LEVEL_DEBUG,
    STASDR_LOG_LEVEL_INFO,
    STASDR_LOG_LEVEL_WARNING,
    STASDR_LOG_LEVEL_ERROR,
    STASDR_LOG_LEVEL_CRITICAL,
    STASDR_LOG_LEVEL_SILENT
  } stasdr_log_level;
  void stasdr_log_set_verbosity(stasdr_log_level level);
  void stasdr_version(struct stasdr_version *version);
  const char *stasdr_strerror(int error);
  typedef enum
  {
    STASDR_LNA_GAIN_UNKNOWN,
    STASDR_LNA_GAIN_BYPASS,
    STASDR_LNA_GAIN_MID,
    STASDR_LNA_GAIN_MAX
  } stasdr_lna_gain;
  int stasdr_set_txvga2(struct stasdr *dev, int gain);
  int stasdr_get_txvga2(struct stasdr *dev, int *gain);
  int stasdr_set_txvga1(struct stasdr *dev, int gain);
  int stasdr_get_txvga1(struct stasdr *dev, int *gain);
  int stasdr_set_lna_gain(struct stasdr *dev, stasdr_lna_gain gain);
  int stasdr_get_lna_gain(struct stasdr *dev, stasdr_lna_gain *gain);
  int stasdr_set_rxvga1(struct stasdr *dev, int gain);
  int stasdr_get_rxvga1(struct stasdr *dev, int *gain);
  int stasdr_set_rxvga2(struct stasdr *dev, int gain);
  int stasdr_get_rxvga2(struct stasdr *dev, int *gain);
  typedef enum
  {
    STASDR_SAMPLING_UNKNOWN,
    STASDR_SAMPLING_INTERNAL,
    STASDR_SAMPLING_EXTERNAL
  } stasdr_sampling;
  int stasdr_set_sampling(struct stasdr *dev, stasdr_sampling
    sampling);
  int stasdr_get_sampling(struct stasdr *dev, stasdr_sampling
    *sampling);
  typedef enum
  {
    STASDR_LPF_NORMAL,
    STASDR_LPF_BYPASSED,
    STASDR_LPF_DISABLED
  } stasdr_lpf_mode;
  int stasdr_set_lpf_mode(struct stasdr *dev, stasdr_channel ch,
    stasdr_lpf_mode mode);
  int stasdr_get_lpf_mode(struct stasdr *dev, stasdr_channel ch,
    stasdr_lpf_mode *mode);
  typedef enum
  {
    STASDR_SMB_MODE_INVALID = -1,
    STASDR_SMB_MODE_DISABLED,
    STASDR_SMB_MODE_OUTPUT,
    STASDR_SMB_MODE_INPUT,
    STASDR_SMB_MODE_UNAVAILBLE
  } stasdr_smb_mode;
  int stasdr_set_smb_mode(struct stasdr *dev, stasdr_smb_mode mode);
  int stasdr_get_smb_mode(struct stasdr *dev, stasdr_smb_mode *mode);
  int stasdr_set_rational_smb_frequency(struct stasdr *dev, struct
    stasdr_rational_rate *rate, struct stasdr_rational_rate *actual);
  int stasdr_set_smb_frequency(struct stasdr *dev, uint32_t rate,
    uint32_t *actual);
  int stasdr_get_rational_smb_frequency(struct stasdr *dev, struct
    stasdr_rational_rate *rate);
  int stasdr_get_smb_frequency(struct stasdr *dev, unsigned int
    *rate);
  int stasdr_expansion_gpio_read(struct stasdr *dev, uint32_t *val);
  int stasdr_expansion_gpio_write(struct stasdr *dev, uint32_t val);
  int stasdr_expansion_gpio_masked_write(struct stasdr *dev, uint32_t
    mask, uint32_t value);
  int stasdr_expansion_gpio_dir_read(struct stasdr *dev, uint32_t
    *outputs);
  int stasdr_expansion_gpio_dir_write(struct stasdr *dev, uint32_t
    outputs);
  int stasdr_expansion_gpio_dir_masked_write(struct stasdr *dev,
    uint32_t mask, uint32_t outputs);
  typedef enum
  {
    STASDR_XB200_50M = 0,
    STASDR_XB200_144M,
    STASDR_XB200_222M,
    STASDR_XB200_CUSTOM,
    STASDR_XB200_AUTO_1DB,
    STASDR_XB200_AUTO_3DB
  } stasdr_xb200_filter;
  typedef enum
  {
    STASDR_XB200_BYPASS = 0,
    STASDR_XB200_MIX
  } stasdr_xb200_path;
  typedef enum
  {
    STASDR_XB300_TRX_INVAL = -1,
    STASDR_XB300_TRX_TX = 0,
    STASDR_XB300_TRX_RX,
    STASDR_XB300_TRX_UNSET
  } stasdr_xb300_trx;
  typedef enum
  {
    STASDR_XB300_AMP_INVAL = -1,
    STASDR_XB300_AMP_PA = 0,
    STASDR_XB300_AMP_LNA,
    STASDR_XB300_AMP_PA_AUX
  } stasdr_xb300_amplifier;
  int stasdr_xb200_set_filterbank(struct stasdr *dev, stasdr_channel
    ch, stasdr_xb200_filter filter);
  int stasdr_xb200_get_filterbank(struct stasdr *dev, stasdr_channel
    ch, stasdr_xb200_filter *filter);
  int stasdr_xb200_set_path(struct stasdr *dev, stasdr_channel ch,
    stasdr_xb200_path path);
  int stasdr_xb200_get_path(struct stasdr *dev, stasdr_channel ch,
    stasdr_xb200_path *path);
  int stasdr_xb300_set_trx(struct stasdr *dev, stasdr_xb300_trx trx);
  int stasdr_xb300_get_trx(struct stasdr *dev, stasdr_xb300_trx
    *trx);
  int stasdr_xb300_set_amplifier_enable(struct stasdr *dev,
    stasdr_xb300_amplifier amp, bool enable);
  int stasdr_xb300_get_amplifier_enable(struct stasdr *dev,
    stasdr_xb300_amplifier amp, bool *enable);
  int stasdr_xb300_get_output_power(struct stasdr *dev, float *val);
  typedef enum
  {
    STASDR_DC_CAL_INVALID = -1,
    STASDR_DC_CAL_LPF_TUNING,
    STASDR_DC_CAL_TX_LPF,
    STASDR_DC_CAL_RX_LPF,
    STASDR_DC_CAL_RXVGA2
  } stasdr_cal_module;
  int stasdr_calibrate_dc(struct stasdr *dev, stasdr_cal_module
    module);
  int stasdr_dac_write(struct stasdr *dev, uint16_t val);
  int stasdr_dac_read(struct stasdr *dev, uint16_t *val);
  int stasdr_si5338_read(struct stasdr *dev, uint8_t address, uint8_t
    *val);
  int stasdr_si5338_write(struct stasdr *dev, uint8_t address, uint8_t
    val);
  int stasdr_lms_read(struct stasdr *dev, uint8_t address, uint8_t
    *val);
  int stasdr_lms_write(struct stasdr *dev, uint8_t address, uint8_t
    val);
  struct stasdr_lms_dc_cals
  {
    int16_t lpf_tuning;
    int16_t tx_lpf_i;
    int16_t tx_lpf_q;
    int16_t rx_lpf_i;
    int16_t rx_lpf_q;
    int16_t dc_ref;
    int16_t rxvga2a_i;
    int16_t rxvga2a_q;
    int16_t rxvga2b_i;
    int16_t rxvga2b_q;
  };
  int stasdr_lms_set_dc_cals(struct stasdr *dev, const struct
    stasdr_lms_dc_cals *dc_cals);
  int stasdr_lms_get_dc_cals(struct stasdr *dev, struct
    stasdr_lms_dc_cals *dc_cals);
  int stasdr_xb_spi_write(struct stasdr *dev, uint32_t val);
  int stasdr_get_bias_tee(struct stasdr *dev, stasdr_channel ch, bool
    *enable);
  int stasdr_set_bias_tee(struct stasdr *dev, stasdr_channel ch, bool
    enable);
  int stasdr_get_rfic_register(struct stasdr *dev, uint16_t address,
    uint8_t *val);
  int stasdr_set_rfic_register(struct stasdr *dev, uint16_t address,
    uint8_t val);
  int stasdr_get_rfic_temperature(struct stasdr *dev, float *val);
  int stasdr_get_rfic_rssi(struct stasdr *dev, stasdr_channel ch,
    int32_t *pre_rssi, int32_t *sym_rssi);
  int stasdr_get_rfic_ctrl_out(struct stasdr *dev, uint8_t *ctrl_out);
  typedef enum
  {
    STASDR_RFIC_RXFIR_BYPASS = 0,
    STASDR_RFIC_RXFIR_CUSTOM,
    STASDR_RFIC_RXFIR_DEC1,
    STASDR_RFIC_RXFIR_DEC2,
    STASDR_RFIC_RXFIR_DEC4
  } stasdr_rfic_rxfir;
  typedef enum
  {
    STASDR_RFIC_TXFIR_BYPASS = 0,
    STASDR_RFIC_TXFIR_CUSTOM,
    STASDR_RFIC_TXFIR_INT1,
    STASDR_RFIC_TXFIR_INT2,
    STASDR_RFIC_TXFIR_INT4
  } stasdr_rfic_txfir;
  int stasdr_get_rfic_rx_fir(struct stasdr *dev, stasdr_rfic_rxfir
    *rxfir);
  int stasdr_set_rfic_rx_fir(struct stasdr *dev, stasdr_rfic_rxfir
    rxfir);
  int stasdr_get_rfic_tx_fir(struct stasdr *dev, stasdr_rfic_txfir
    *txfir);
  int stasdr_set_rfic_tx_fir(struct stasdr *dev, stasdr_rfic_txfir
    txfir);
  int stasdr_get_pll_lock_state(struct stasdr *dev, bool *locked);
  int stasdr_get_pll_enable(struct stasdr *dev, bool *enabled);
  int stasdr_set_pll_enable(struct stasdr *dev, bool enable);
  int stasdr_get_pll_refclk_range(struct stasdr *dev, const struct
    stasdr_range **range);
  int stasdr_get_pll_refclk(struct stasdr *dev, uint64_t *frequency);
  int stasdr_set_pll_refclk(struct stasdr *dev, uint64_t frequency);
  int stasdr_get_pll_register(struct stasdr *dev, uint8_t address,
    uint32_t *val);
  int stasdr_set_pll_register(struct stasdr *dev, uint8_t address,
    uint32_t val);
  typedef enum
  {
    STASDR_UNKNOWN,
    STASDR_PS_DC,
    STASDR_PS_USB_VBUS
  } stasdr_power_sources;
  int stasdr_get_power_source(struct stasdr *dev,
    stasdr_power_sources *val);
  typedef enum
  {
    CLOCK_SELECT_ONBOARD,
    CLOCK_SELECT_EXTERNAL
  } stasdr_clock_select;
  int stasdr_get_clock_select(struct stasdr *dev, stasdr_clock_select
    *sel);
  int stasdr_set_clock_select(struct stasdr *dev, stasdr_clock_select
    sel);
  int stasdr_get_clock_output(struct stasdr *dev, bool *state);
  int stasdr_set_clock_output(struct stasdr *dev, bool enable);
  typedef enum
  {
    STASDR_PMIC_CONFIGURATION,
    STASDR_PMIC_VOLTAGE_SHUNT,
    STASDR_PMIC_VOLTAGE_BUS,
    STASDR_PMIC_POWER,
    STASDR_PMIC_CURRENT,
    STASDR_PMIC_CALIBRATION
  } stasdr_pmic_register;
  int stasdr_get_pmic_register(struct stasdr *dev,
    stasdr_pmic_register reg, void *val);
  typedef struct
  {
    uint32_t tx1_rfic_port;
    uint32_t tx1_spdt_port;
    uint32_t tx2_rfic_port;
    uint32_t tx2_spdt_port;
    uint32_t rx1_rfic_port;
    uint32_t rx1_spdt_port;
    uint32_t rx2_rfic_port;
    uint32_t rx2_spdt_port;
  } stasdr_rf_switch_config;
  int stasdr_get_rf_switch_config(struct stasdr *dev,
    stasdr_rf_switch_config *config);
"""
