/**
 * @brief Handle the GPIO pins (libgpiod v2)
 *
 * Compile with -DTEST to get a stand-alone pin test program.
 */
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <assert.h>

#include "gpio.h"

/// @note This is a plain C string (not std::string) so it is initialized
/// before any code runs.  Static GpioPin objects in other files (such as
/// SilentGPIO in garden.cpp) exist before main() starts.
static const char* const CONSUMER = "orange-empire";	///< Consumer name shown by gpioinfo

/**
 * @brief Create a gpio pin instance
 *
 * Nothing touches the hardware here, so it is safe to create static
 * GpioPin objects.  The chip is found and the line requested by
 * OpenInput() or OpenOutput().
 *
 * @param _GpioPinName Name of the pin (for example "GPIO18")
 */
GpioPin::GpioPin(const char* const _GpioPinName):GpioPinName(_GpioPinName)
{
}

/**
 * @brief Find the chip that has our line and request it
 *
 * @param Settings How to configure the line
 * @throws std::runtime_error if no chip has a line with our name
 * @throws std::system_error if the request fails (EBUSY if another
 *         process owns the line)
 */
void GpioPin::Open(const gpiod::line_settings& Settings)
{
    std::lock_guard<std::mutex> Guard(Lock);
    assert(Request == nullptr);	// Pin opened twice

    for (const auto& Entry: std::filesystem::directory_iterator("/dev")) {
	if (!gpiod::is_gpiochip_device(Entry.path()))
	    continue;

	gpiod::chip Chip(Entry.path());	// The chip we are checking
	const int LineOffset = Chip.get_line_offset_from_name(GpioPinName);
	if (LineOffset < 0)
	    continue;

	Offset = static_cast<unsigned int>(LineOffset);
	// Documentation: https://libgpiod.readthedocs.io/en/latest/cpp_request.html
	Request = std::make_unique<gpiod::line_request>(Chip.prepare_request()
	    .set_consumer(CONSUMER)
	    .add_line_settings(Offset, Settings)
	    .do_request());
	// The request stays valid after the chip object is closed
	return;
    }
    throw std::runtime_error(std::string("No GPIO line named ") + GpioPinName);
}

/**
 * @brief Open the GPIO pin for reading
 *
 * @param PullUp Enable the internal pull-up resistor (default)
 * @param ActiveLow Invert the pin, so a pin pulled to ground reads
 * 	GPIO_ON.  Use for a switch that shorts the pin to ground.
 */
// cppcheck-suppress unusedFunction ; Don't care if not used
void GpioPin::OpenInput(const bool PullUp, const bool ActiveLow)
{
    Open(gpiod::line_settings()
	.set_direction(gpiod::line::direction::INPUT)
	.set_active_low(ActiveLow)
	.set_bias(PullUp ? gpiod::line::bias::PULL_UP : gpiod::line::bias::DISABLED));
}

/**
 * @brief Open the GPIO pin for writing
 *
 * @param InitialValue Value the pin is driven to as soon as it is requested
 */
// cppcheck-suppress unusedFunction ; may be used elsewhere
void GpioPin::OpenOutput(const bool InitialValue)
{
    Open(gpiod::line_settings()
	.set_direction(gpiod::line::direction::OUTPUT)
	.set_output_value(InitialValue ?
	    gpiod::line::value::ACTIVE : gpiod::line::value::INACTIVE));
}

/**
 * @brief Get the value of a pin
 *
 * OpenInput (or OpenOutput) must be called before this
 *
 * @return True if pin is set, false otherwise
 */
// cppcheck-suppress unusedFunction ; Don't care if not used
GPIO_STATE GpioPin::Get(void) const
{
    std::lock_guard<std::mutex> Guard(Lock);
    assert(Request != nullptr);	// OpenInput() or OpenOutput() not called
    return ((Request->get_value(Offset) == gpiod::line::value::ACTIVE) ? GPIO_STATE::GPIO_ON : GPIO_STATE::GPIO_OFF);
}

/**
 * @brief Set the value of a gpio pin
 *
 * OpenOutput must be called before this
 *
 * @param Value The value to set the pin to
 */
// cppcheck-suppress unusedFunction ; may be used elsewhere
void GpioPin::Set(const bool Value)
{
    std::lock_guard<std::mutex> Guard(Lock);
    assert(Request != nullptr);	// OpenOutput() not called
    Request->set_value(Offset, Value ?
	gpiod::line::value::ACTIVE :
	gpiod::line::value::INACTIVE);
}

#ifdef TEST
#include <iostream>
#include <unistd.h>

static const char* const PIN_NAME = "GPIO21";	///< Name of the pin to use
/**
 * @brief Test the input pin functions
 */
static void TestInput(void)
{
    GpioPin ThePin(PIN_NAME);	// Pin we are going to test
    ThePin.OpenInput();

    while (true) {
	bool Value  = ThePin.Get();

	std::cout << "Value is " << Value << std::endl;
	while (true) {
	    sleep(1);
	    bool NewValue = ThePin.Get();
	    if (NewValue != Value)
		break;
	}
    }
}
/**
 * @brief Test the output pin functions
 */
static void TestOutput(void)
{
    GpioPin ThePin(PIN_NAME);	// Pin we are going to test
    ThePin.OpenOutput();

    while (true) {
	std::string Dummy;	// Something to read

	std::cout << "Setting value to true" << std::endl;
	ThePin.Set(true);
	std::cout << "Next? " << std::flush;
	std::getline(std::cin, Dummy);

	std::cout << "Setting value to false" << std::endl;
	ThePin.Set(false);
	std::cout << "Next? " << std::flush;
	std::getline(std::cin, Dummy);

    }
}

int main(int argc, char* argv[])
{
    try {
	if (argc != 2) {
	    std::cerr << "Usage is " << argv[0] << " (I|O)" << std::endl;
	    exit(8);
	}
	switch (argv[1][0]) {
	    case 'i':
	    case 'I':
		std::cout << "Test input" << std::endl;
		TestInput();
		break;
	    case 'o':
	    case 'O':
		std::cout << "Test output" << std::endl;
		TestOutput();
		break;
	    default:
		std::cerr << "Usage is " << argv[0] << " (I|O)" << std::endl;
		exit(8);
	}
    }
    catch (const std::system_error& e) {
        std::cerr << "System error: " << e.what()
                  << " (code: " << e.code() << ")" << std::endl;
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return (0);
}
#endif // TEST
