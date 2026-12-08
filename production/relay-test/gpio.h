/**
 * @brief A single GPIO pin, accessed through libgpiod (v2 API)
 */
#pragma once
#include <memory>
#include <mutex>
#include <gpiod.hpp>
/**
 * @brief A single named GPIO pin
 *
 * Pins are named by their kernel line name (for example "GPIO18").  The
 * name is looked up on every /dev/gpiochip* device, so the same code works
 * on all Raspberry Pi models (including the Pi 5, where the header pins
 * are not on gpiochip0 with some kernel versions).
 *
 * Call OpenInput() or OpenOutput() before using Get() or Set().
 *
 * @note The kernel lets only one process at a time request a GPIO line.
 * If another program (for example the garden daemon) already owns the
 * pin, OpenInput() / OpenOutput() throw std::system_error with the code
 * EBUSY.
 */
enum class GPIO_STATE {GPIO_OFF, GPIO_ON};	///< State of a GPIO pin
						
class GpioPin {
    public:
	const char* const GpioPinName;	///< Name of the pin
    private:
	unsigned int Offset = 0;	///< Offset of the pin on its chip
	std::unique_ptr<gpiod::line_request> Request;	///< Line request (input or output)
	mutable std::mutex Lock;	///< Line requests are not thread safe
    public:
	explicit GpioPin(const char* const _GpioPinName);
	GpioPin() = delete;
	GpioPin(const GpioPin&) = delete;
	GpioPin(GpioPin&&) = delete;
	GpioPin& operator = (const GpioPin&) = delete;
	GpioPin& operator = (GpioPin&&) = delete;
	~GpioPin() = default;
    public:
	void OpenInput(const bool PullUp = true, const bool ActiveLow = false);
	void OpenOutput(const bool InitialValue = false);
	void Set(const bool Value);
	GPIO_STATE Get() const;
	/// @return True if OpenInput() or OpenOutput() has been called
	// cppcheck-suppress unusedFunction ; may be used elsewhere
	bool IsOpen() const { return (Request != nullptr); }
    private:
	void Open(const gpiod::line_settings& Settings);
};
