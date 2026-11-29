/**
 * @brief A single GPIO pin, accessed through libgpiod
 */
#pragma once
#include <gpiod.hpp>
/**
 * @brief A single named GPIO pin
 *
 * Call OpenInput() or OpenOutput() before using Get() or Set().
 */
class GpioPin {
    public:
	const char* const GpioPinName;	///< Name of the pin
    private:
	bool Init = false;	///< Did we init the pin?
	int Offset = -1;	///< Offset of the input pin
	std::shared_ptr<gpiod::line_request> Request = nullptr; ///< Request (for input)
    public:
	GpioPin(const char* const GpioPinName);
	GpioPin() = delete;
	GpioPin(const GpioPin&) = delete;
	GpioPin(GpioPin&&) = delete;
	GpioPin& operator = (const GpioPin&) = delete;
	GpioPin& operator = (GpioPin&&) = delete;
	~GpioPin() = default;
    public:
	void OpenInput();
	void OpenOutput();
	void Set(const bool Value);
	bool Get() const;
};
