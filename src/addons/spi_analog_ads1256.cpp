#include "spi_analog_ads1256.h"
#include "storagemanager.h"

bool SPIAnalog1256Input::available() {
    const AnalogADS1256Options& options = Storage::getInstance().getAddonOptions().analogADS1256Options;
    return (options.enabled && PeripheralManager::getInstance().isSPIEnabled(options.spiBlock));
}

void SPIAnalog1256Input::setup() {
    const AnalogADS1256Options& options = Storage::getInstance().getAddonOptions().analogADS1256Options;
    PeripheralSPI* spi = PeripheralManager::getInstance().getSPI(options.spiBlock);
    enableTriggers = options.enableTriggers;
    readChannelCount = 4 + (enableTriggers ? 2 : 0);
    analogMax = options.avdd / 10.0f;

    Gamepad * gamepad = Storage::getInstance().GetGamepad();
    gamepad->hasAnalogTriggers = enableTriggers;

    // Init our ADS1256 library
    ads = new ADS1256(spi, options.drdyPin, -1, -1, options.csPin, (float)ADS1256_VREF_VOLTAGE);
    ads->init(ADS1256_DRATE_30000SPS, ADS1256_PGA_1, true);
}

void SPIAnalog1256Input::process() {
    // Read the first X channels
        for (uint8_t i = 0; i < 9; i++) {
        float v = ads->convertToVoltage(ads->cycleSingle());
        if (i < readChannelCount) values[i] = v;
        if (i == 8) values[0] = v;
    }
    // Tells the ADC we're done sampling and flags to reset
    // the read cycle next time an ADC read is performed
    ads->stopConversion();

    Gamepad * gamepad = Storage::getInstance().GetGamepad();

    gamepad->state.lx = convert24to16bit(values[0]);
    gamepad->state.ly = convert24to16bit(values[1]);
    gamepad->state.rx = convert24to16bit(values[2]);
    gamepad->state.ry = convert24to16bit(values[3]);

    if (enableTriggers) {
        gamepad->hasAnalogTriggers = enableTriggers;
			//PS5 trigger fix at 3.3V
        //gamepad->state.lt = convert24to8bit(values[4]);
        //gamepad->state.rt = convert24to8bit(values[5]);

			//Claude, l niet genoeg marge
			  //float l = std::clamp((1.62f - values[4]) / (1.62f - 0.58f), 0.0f, 1.0f);
        //gamepad->state.lt = (uint8_t)(255.f * l);
        //float r = std::clamp((1.50f - values[5]) / (1.50f - 0.52f), 0.0f, 1.0f);
        //gamepad->state.rt = (uint8_t)(255.f * r);

			  // Rust = ~1.528V (marge tot 1.49V), Volledig ingedrukt = 0.46V (geen marge) - Gemini
        float l = std::clamp((1.49f - values[4]) / (1.49f - 0.46f), 0.0f, 1.0f);
        gamepad->state.lt = (uint8_t)(255.f * l);

        float r = std::clamp((1.49f - values[5]) / (1.49f - 0.46f), 0.0f, 1.0f);
        gamepad->state.rt = (uint8_t)(255.f * r);

    }
}

uint8_t SPIAnalog1256Input::convert24to8bit(float voltage) {
    float ratio = std::clamp(voltage, 0.0f, analogMax) / analogMax;
    return (uint8_t)(255.f * ratio);
}

uint16_t SPIAnalog1256Input::convert24to16bit(float voltage) {
    float ratio = std::clamp(voltage, 0.0f, analogMax) / analogMax;
    return (uint16_t)(65535.f * ratio);
}
