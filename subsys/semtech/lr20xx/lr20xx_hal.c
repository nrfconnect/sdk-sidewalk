#include <lr20xx_radio.h>
#include <lr20xx_hal.h>
#include <assert.h>

#include <sid_pal_log_ifc.h>
#include <sid_pal_delay_ifc.h>

#define SEMTECH_BOOTUP_DELAY_US			20000
#define SEMTECH_MAX_WAIT_ON_BUSY_CNT_US		40000
#define SEMTECH_STDBY_STATE_DELAY_US	10
#define DEFAULT_WAKEUP_DELAY			97

static sid_error_t lr20xx_wait_on_busy(const halo_drv_semtech_ctx_t *drv_ctx, unsigned max_wait_us)
{
	assert(drv_ctx);

	uint8_t is_radio_busy = 0;
	uint16_t cnt = 0;
	sid_error_t err = SID_ERROR_NONE;

	while (cnt++ < max_wait_us) {
		err = sid_pal_gpio_read(drv_ctx->config->gpios.radio_busy, &is_radio_busy);
		if (err != SID_ERROR_NONE) {
			SID_PAL_LOG_ERROR("%d = sid_pal_gpio_read(%u,) for radio_busy", err, drv_ctx->config->gpios.radio_busy);
			return err;
		}
		if (!is_radio_busy) {
			break;
		}
		sid_pal_delay_us(SEMTECH_STDBY_STATE_DELAY_US);
	}

	if (cnt >= max_wait_us) {
		return SID_ERROR_BUSY;
	}

	return SID_ERROR_NONE;
}

const char *chip_mode_to_str(lr20xx_system_chip_modes_t chipMode)
{
	switch (chipMode) {
		case LR20XX_SYSTEM_CHIP_MODE_SLEEP: return "SLEEP";
		case LR20XX_SYSTEM_CHIP_MODE_STBY_RC: return "STBY_RC";
		case LR20XX_SYSTEM_CHIP_MODE_STBY_XOSC: return "STBY_XOSC";
		case LR20XX_SYSTEM_CHIP_MODE_FS: return "FS";
		case LR20XX_SYSTEM_CHIP_MODE_RX: return "RX";
		case LR20XX_SYSTEM_CHIP_MODE_TX: return "TX";
		default: return "unknown";
	}
}

lr20xx_hal_status_t lr20xx_hal_wakeup(const void *context)
{
	halo_drv_semtech_ctx_t *drv_ctx = (halo_drv_semtech_ctx_t *)context;

	if (drv_ctx == NULL) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	if (drv_ctx->radio_state != SID_PAL_RADIO_SLEEP && !drv_ctx->sleeping) {
		SID_HAL_LOG_WARNING("!SID_PAL_RADIO_SLEEP and !sleeping");
		return LR20XX_HAL_STATUS_OK;
	}

	if (sid_pal_gpio_write(drv_ctx->config->bus_selector.client_selector, 0) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("client_selector pin write fail");
		return LR20XX_HAL_STATUS_ERROR;
	}

	sid_pal_delay_us(drv_ctx->config->wakeup_delay_us? drv_ctx->config->wakeup_delay_us : DEFAULT_WAKEUP_DELAY);

	/* pull up NSS pin again to allow transactions */
	if (sid_pal_gpio_write(drv_ctx->config->bus_selector.client_selector, 1) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("client_selector pin write fail");
		return LR20XX_HAL_STATUS_ERROR;
	}

	/* Wait for chip to be ready */
	if (lr20xx_wait_on_busy(drv_ctx, SEMTECH_MAX_WAIT_ON_BUSY_CNT_US) != SID_ERROR_NONE) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	drv_ctx->sleeping = false;

	return LR20XX_HAL_STATUS_OK;
}

static lr20xx_hal_status_t lr20xx_hal_rdwr(const halo_drv_semtech_ctx_t* cctx,
										const uint8_t* command,
										const uint16_t command_length,
										uint8_t* data,
										const uint16_t data_length,
										bool read)
{
	halo_drv_semtech_ctx_t* ctx = (halo_drv_semtech_ctx_t*) cctx;
	assert(ctx);

	if ((command_length + data_length) > ctx->config->internal_buffer.size) {
		SID_PAL_LOG_ERROR("internal_buffer size, need %u + %u", command_length, data_length);
		return LR20XX_HAL_STATUS_ERROR;
	}

	if (cctx->sleeping) {
		lr20xx_hal_status_t err;
		if ((err = lr20xx_hal_wakeup(cctx)) != LR20XX_HAL_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail wakeup %d", err);
		}
	}

	if (lr20xx_wait_on_busy(ctx, SEMTECH_MAX_WAIT_ON_BUSY_CNT_US) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("rdwr start wait_on_busy %02x%02x", command[0], command[1]);
		return LR20XX_HAL_STATUS_ERROR;
	}

#ifdef LOCAL_DEBUG
	SID_HAL_LOG_INFO("-----------------------------");
	SID_HAL_LOG_INFO((read)? "Command (read):" : "Command (write):");
	SID_HAL_LOG_HEXDUMP_INFO(command, command_length);
	if (!read && data_length > 0) {
		SID_HAL_LOG_INFO("Data:");
		SID_HAL_LOG_HEXDUMP_INFO(data, data_length);
	}
#endif

	size_t size = command_length;
	uint8_t *buff = ctx->config->internal_buffer.p;
	memcpy(buff, command, command_length);
	if (!read && data_length > 0) {
		size += data_length;
		memcpy(&buff[command_length], data, data_length);
	}

	int err = ctx->bus_iface->xfer(ctx->bus_iface, &ctx->config->bus_selector, buff, buff, size); // rdwr
	if (err != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("rdwr xfer write");
		return LR20XX_HAL_STATUS_ERROR;
	}

	ctx->last.stat.word = buff[0]; // Stat[15:8]
	ctx->last.stat.word <<= 8;
	ctx->last.stat.word |= buff[1]; // Stat[7:0]
	if ((ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_PERR || ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_FAIL) && ctx->last.command) {
		const char *str = "?";
		if (ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_PERR)
			str = "PERR";
		else if (ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_FAIL)
			str = "FAIL";
		SID_HAL_LOG_WARNING("during %02x%02x, Command 0x%.4X failed; %s, %s", command[0], command[1], ctx->last.command, str, chip_mode_to_str(ctx->last.stat.bits.chip_mode));
		ctx->last.failedCommand = ctx->last.command;
	}

	ctx->last.command = (command[0] << 8) | command[1];
	if (ctx->last.command == 0x127)
		ctx->sleeping = true;

#ifdef LOCAL_DEBUG
	SID_HAL_LOG_INFO("Read back");
	SID_HAL_LOG_HEXDUMP_INFO(empty, size);
#endif

	if (!read) {
		return LR20XX_HAL_STATUS_OK;
	}

	if (lr20xx_wait_on_busy(ctx, SEMTECH_MAX_WAIT_ON_BUSY_CNT_US) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("rdwr busy read");
		return LR20XX_HAL_STATUS_ERROR;
	}

	size = data_length + 2; // responses starting always with two status bytes
	buff = ctx->config->internal_buffer.p;
	memset(buff, 0, size);
	err = ctx->bus_iface->xfer(ctx->bus_iface, &ctx->config->bus_selector, buff, buff, size); // rdwr
	if (err != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("rdwr xfer read");
		return LR20XX_HAL_STATUS_ERROR;
	}

	ctx->last.stat.word = buff[0]; // Stat[15:8]
	ctx->last.stat.word <<= 8;
	ctx->last.stat.word |= buff[1]; // Stat[7:0]
	if ((ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_PERR || ctx->last.stat.bits.command_status == LR20XX_SYSTEM_CMD_STATUS_FAIL) && ctx->last.command) {
		SID_HAL_LOG_WARNING("Command rsp 0x%.4X failed %d", ctx->last.command, ctx->last.stat.bits.command_status);
	}

#ifdef LOCAL_DEBUG
	SID_HAL_LOG_INFO("Data");
	SID_HAL_LOG_HEXDUMP_INFO(buff, size);
#endif

	memcpy(data, &buff[2], data_length); // responses starting always with two status bytes

	return LR20XX_HAL_STATUS_OK;
}

lr20xx_hal_status_t lr20xx_hal_write(const void* context, const uint8_t* command, const uint16_t command_length,
									 const uint8_t* data, const uint16_t data_length)
{
	lr20xx_hal_status_t ret;
	/* For write data can be null and data length 0 */
	if ( context == NULL || command == NULL || command_length == 0) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	ret = lr20xx_hal_rdwr(context, command, command_length, (void*)data, data_length, false);
	if (ret != LR20XX_HAL_STATUS_OK) {
		SID_HAL_LOG_WARNING("write, %d = lr20xx_hal_rdwr", ret);
	}
	return ret;
}

lr20xx_hal_status_t lr20xx_hal_read(const void* context, const uint8_t* command, const uint16_t command_length,
									 uint8_t* data, const uint16_t data_length)
{
	lr20xx_hal_status_t ret;
	if ( context == NULL || command == NULL || data == NULL || command_length == 0 || data_length == 0) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	ret = lr20xx_hal_rdwr(context, command, command_length, data, data_length, true);
	return ret;
}

lr20xx_hal_status_t lr20xx_hal_reset(const void *ctx)
{
	if (NULL == ctx) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	const halo_drv_semtech_ctx_t *drv_ctx = (halo_drv_semtech_ctx_t *)ctx;

	if (sid_pal_gpio_set_direction(drv_ctx->config->gpios.power,
		SID_PAL_GPIO_DIRECTION_OUTPUT) != SID_ERROR_NONE) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	if (sid_pal_gpio_output_mode(drv_ctx->config->gpios.power,
		SID_PAL_GPIO_OUTPUT_PUSH_PULL) != SID_ERROR_NONE) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	if (sid_pal_gpio_write(drv_ctx->config->gpios.power, 0) != SID_ERROR_NONE) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	sid_pal_delay_us(SEMTECH_BOOTUP_DELAY_US);
	if (sid_pal_gpio_write(drv_ctx->config->gpios.power, 1) != SID_ERROR_NONE) {
		return LR20XX_HAL_STATUS_ERROR;
	}

	sid_pal_delay_us(SEMTECH_BOOTUP_DELAY_US);

	return LR20XX_HAL_STATUS_OK;
}

lr20xx_hal_status_t lr20xx_hal_direct_read_fifo( const void* context, const uint8_t* command,
												 const uint16_t command_length, uint8_t* data,
												 const uint16_t data_length )

{
	halo_drv_semtech_ctx_t* ctx = (halo_drv_semtech_ctx_t*) context;
	assert(ctx);

	if ((data_length + command_length) > ctx->config->internal_buffer.size) {
		SID_PAL_LOG_ERROR("internal_buffer too small, need %u", data_length + command_length);
		return LR20XX_HAL_STATUS_ERROR;
	}

	if (ctx->sleeping) {
		lr20xx_hal_status_t err;
		if ((err = lr20xx_hal_wakeup(ctx)) != LR20XX_HAL_STATUS_OK) {
			SID_PAL_LOG_ERROR("fail wakeup %d", err);
		}
	}

	if (lr20xx_wait_on_busy(ctx, SEMTECH_MAX_WAIT_ON_BUSY_CNT_US) != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("rdwr start wait_on_busy %02x%02x", command[0], command[1]);
		return LR20XX_HAL_STATUS_ERROR;
	}

	uint8_t *buff = ctx->config->internal_buffer.p;
	memcpy(buff, command, command_length);
	memset(&buff[command_length], 0, data_length);
	int err = ctx->bus_iface->xfer(ctx->bus_iface, &ctx->config->bus_selector, buff, buff, command_length + data_length ); // drf
	if (err != SID_ERROR_NONE) {
		SID_PAL_LOG_ERROR("direct_read_fifo xfer");
		return LR20XX_HAL_STATUS_ERROR;
	}

	ctx->last.stat.word = buff[0]; // Stat[15:8]
	ctx->last.stat.word <<= 8;
	ctx->last.stat.word |= buff[1]; // Stat[7:0]
	uint8_t cmdStatus = ctx->last.stat.bits.command_status;
	if (cmdStatus == LR20XX_SYSTEM_CMD_STATUS_PERR || cmdStatus == LR20XX_SYSTEM_CMD_STATUS_FAIL) {

		const char *str = "?";
		if (cmdStatus == LR20XX_SYSTEM_CMD_STATUS_PERR)
			str = "PERR";
		else if (cmdStatus == LR20XX_SYSTEM_CMD_STATUS_FAIL)
			str = "FAIL";
		SID_PAL_LOG_WARNING("during %02x%02x, Command 0x%.4X failed; %s, %s", command[0], command[1], ctx->last.command, str, chip_mode_to_str(ctx->last.stat.bits.chip_mode));
		ctx->last.failedCommand = ctx->last.command;
	} else /*{
		LOG_INF("OK command status %d", cmdStatus);
	}*/
	if (command_length > 2) {
		SID_PAL_LOG_WARNING("command_length > 2: %u", command_length);
	}
	ctx->last.command = (command[0] << 8) | command[1]; // only first two bytes saved

	memcpy(data, &buff[command_length], data_length);
	//LOG_HEXDUMP_INF(data, data_length, "DRF-data");

	return LR20XX_HAL_STATUS_OK;
}


