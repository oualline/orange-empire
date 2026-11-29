/**
 * @brief Handle the GPIO pins (libgpiod)
 *
 * Compile with -DTEST to get a stand-alone pin test program.
 */
#include <memory>
#include <assert.h>

#include "gpio.h"

/// @note These are plain C strings (not std::string) so they are initialized
/// before any code runs.  Static GpioPin objects in other files (such as
/// SilentGPIO in garden.cpp) use them from their constructors.
static const char* const CHIP_PATH = "/dev/gpiochip0";  ///< Path to GPIO chip device
static const char* const CONSUMER = "gpio_module";       ///< Consumer name for this application

std::shared_ptr<gpiod::chip> Chip;		///< The chip we are using

/**
 * @brief Create a gpio pin instance
 *
 * @param _GpioPinName Name of the pin (for example "GPIO18")
 */
GpioPin::GpioPin(const char* const _GpioPinName):GpioPinName(_GpioPinName)
{
    if (Chip == nullptr) {
	// Get the chip
	Chip = std::make_shared<gpiod::chip>(gpiod::chip(CHIP_PATH));
    }
}
/**
 * @brief Open the GPIO pin for reading
 */
void GpioPin::OpenInput(void)
{
    assert(Init == false);
    Offset = Chip->get_line_offset_from_name(GpioPinName);
    Init = true;

    // Create line settings for input
    auto Settings = gpiod::line_settings()
	.set_direction(gpiod::line::direction::INPUT)
	.set_bias(gpiod::line::bias::PULL_UP);
    
    // Prepare and execute the line request using the builder pattern
    // Documentation: https://libgpiod.readthedocs.io/en/latest/classgpiod_1_1request__builder.html
    Request = std::make_shared<gpiod::line_request>(Chip->prepare_request()
	.set_consumer(CONSUMER)
	.add_line_settings(Offset, Settings)
	.do_request());
}
/**
 * @brief Open the GPIO pin for writing
 */
void GpioPin::OpenOutput(void)
{
    assert(Init == false);
    Offset = Chip->get_line_offset_from_name(GpioPinName);
    Init = true;

    // Create line settings for input
    auto Settings = gpiod::line_settings()
	.set_direction(gpiod::line::direction::OUTPUT)
	.set_output_value(gpiod::line::value::INACTIVE);
    
    // Prepare and execute the line request using the builder pattern
    // Documentation: https://libgpiod.readthedocs.io/en/latest/classgpiod_1_1request__builder.html
    Request = std::make_shared<gpiod::line_request>(Chip->prepare_request()
	.set_consumer(CONSUMER)
	.add_line_settings(Offset, Settings)
	.do_request());
}
/**
 * @brief Get the value of a pin
 *
 * OpenInput must be called before this
 *
 * @return True if pin is set, false otherwise
 */
bool GpioPin::Get(void) const
{
    assert(Request != nullptr);	// OpenInput() or OpenOutput() not called
    auto Value = Request->get_value(Offset);
    return (Value == gpiod::line::value::ACTIVE);
}

/**
 * @brief Set the value of a gpio pin
 *
 * @param Value The value to set the pin to
 */
void GpioPin::Set(const bool Value) 
{
    gpiod::line::value RealValue = Value ? 
	gpiod::line::value::ACTIVE : 
	gpiod::line::value::INACTIVE;
    Request->set_value(Offset, RealValue);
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
    } 
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    return (0);
}
#endif // TEST
