#include <Arduino.h>
#include <Adafruit_ICM20X.h>
#include <Adafruit_ICM20948.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128    // OLED display width, in pixels
#define SCREEN_HEIGHT 64    // OLED display height, in pixels
#define OLED_RESET -1       // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32

#define LED_PIN 8  // Pin connected to RGB LED
#define NUM_LEDS 1 // Number of LEDs (usually 1 for onboard)

#define I2C_SDA 47
#define I2C_SCL 48

#define UPDATE_RATE_HZ 60 // Update rate in Hz

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Global Variables
Adafruit_ICM20948 icm;
time_t lastUpdate;

// Function Declarations:
int cycleColour();
int fade();

void setup(void)
{
    // Wait to let the terminal get connected
    delay(1000);
    lastUpdate = millis();

    strip.begin();
    strip.setBrightness(25);
    strip.show(); // Initialize all pixels to 'off'

    strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
    strip.show();

    Serial.begin(115200);

    // while (!Serial)
    // {
    //     delay(10); // Don't know if this works on the ESP32-S3 yet
    // }

    Serial.println("I'm alive!");

    Wire.begin(I2C_SDA, I2C_SCL);

    // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally
    if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS))
    {
        Serial.println(F("SSD1306 allocation failed"));
        for (;;)
            ; // Don't proceed, loop forever
    }

    // Show initial display buffer contents on the screen --
    // the library initializes this with an Adafruit splash screen.
    display.display();
    delay(2000); // Pause for 2 seconds

    // Clear the buffer
    display.clearDisplay();

    display.setTextSize(1);              // Font size
    display.setTextColor(SSD1306_WHITE); // White text
    display.setCursor(0, 2);             // X=0, Y=2 pixels

    // Initialise 9DOF sensor
    if (!icm.begin_I2C())
    {
        Serial.println("Failed to find ICM20948 chip");
        while (1)
        {
            delay(10);
        }
    }

    Serial.println("ICM20948 Found!");

    // Setup accelerometer
    icm.setAccelRange(ICM20948_ACCEL_RANGE_2_G);
    Serial.print("Accelerometer range set to: ");
    switch (icm.getAccelRange())
    {
    case ICM20948_ACCEL_RANGE_2_G:
        Serial.println("+-2G");
        break;
    case ICM20948_ACCEL_RANGE_4_G:
        Serial.println("+-4G");
        break;
    case ICM20948_ACCEL_RANGE_8_G:
        Serial.println("+-8G");
        break;
    case ICM20948_ACCEL_RANGE_16_G:
        Serial.println("+-16G");
        break;
    }

    // Setup Gyro
    icm.setGyroRange(ICM20948_GYRO_RANGE_250_DPS);
    Serial.print("Gyro range set to: ");
    switch (icm.getGyroRange())
    {
    case ICM20948_GYRO_RANGE_250_DPS:
        Serial.println("250 degrees/s");
        break;
    case ICM20948_GYRO_RANGE_500_DPS:
        Serial.println("500 degrees/s");
        break;
    case ICM20948_GYRO_RANGE_1000_DPS:
        Serial.println("1000 degrees/s");
        break;
    case ICM20948_GYRO_RANGE_2000_DPS:
        Serial.println("2000 degrees/s");
        break;
    }

    icm.setAccelRateDivisor(1);
    uint16_t accel_divisor = icm.getAccelRateDivisor();
    float accel_rate = 1125 / (1.0 + accel_divisor);

    Serial.print("Accelerometer data rate divisor set to: ");
    Serial.println(accel_divisor);
    Serial.print("Accelerometer data rate (Hz) is approximately: ");
    Serial.println(accel_rate);

    icm.setGyroRateDivisor(1);
    uint8_t gyro_divisor = icm.getGyroRateDivisor();
    float gyro_rate = 1100 / (1.0 + gyro_divisor);

    Serial.print("Gyro data rate divisor set to: ");
    Serial.println(gyro_divisor);
    Serial.print("Gyro data rate (Hz) is approximately: ");
    Serial.println(gyro_rate);

    // Setup magnetometer
    icm.setMagDataRate(AK09916_MAG_DATARATE_20_HZ);
    Serial.print("Magnetometer data rate set to: ");
    switch (icm.getMagDataRate())
    {
    case AK09916_MAG_DATARATE_SHUTDOWN:
        Serial.println("Shutdown");
        break;
    case AK09916_MAG_DATARATE_SINGLE:
        Serial.println("Single/One shot");
        break;
    case AK09916_MAG_DATARATE_10_HZ:
        Serial.println("10 Hz");
        break;
    case AK09916_MAG_DATARATE_20_HZ:
        Serial.println("20 Hz");
        break;
    case AK09916_MAG_DATARATE_50_HZ:
        Serial.println("50 Hz");
        break;
    case AK09916_MAG_DATARATE_100_HZ:
        Serial.println("100 Hz");
        break;
    }
    Serial.println();
}

void loop()
{
    sensors_event_t accel;
    sensors_event_t gyro;
    sensors_event_t mag;
    sensors_event_t temp;
    icm.getEvent(&accel, &gyro, &temp, &mag);

    display.clearDisplay();
    display.setCursor(0, 2);

    // Serial.print("\t\tTemperature ");
    // Serial.print(temp.temperature);
    // Serial.println(" deg C");

    display.print("Temp: ");
    display.print(temp.temperature);
    display.println("C");

    /* Display the results (acceleration is measured in m/s^2) */
    // Serial.print("\t\tAccel X: ");
    // Serial.print(accel.acceleration.x);
    // Serial.print(" \tY: ");
    // Serial.print(accel.acceleration.y);
    // Serial.print(" \tZ: ");
    // Serial.print(accel.acceleration.z);
    // Serial.println(" m/s^2 ");

    display.print("Acc: ");
    display.print(accel.acceleration.x);
    display.print(", ");
    display.print(accel.acceleration.y);
    display.print(", ");
    display.print(accel.acceleration.z);
    display.println(" m/s^2");

    // Serial.print("\t\tMag X: ");
    // Serial.print(mag.magnetic.x);
    // Serial.print(" \tY: ");
    // Serial.print(mag.magnetic.y);
    // Serial.print(" \tZ: ");
    // Serial.print(mag.magnetic.z);
    // Serial.println(" uT");

    display.print("Mag: ");
    display.print(mag.magnetic.x);
    display.print(", ");
    display.print(mag.magnetic.y);
    display.print(", ");
    display.print(mag.magnetic.z);
    display.println(" uT");

    /* Display the results (acceleration is measured in m/s^2) */
    // Serial.print("\t\tGyro X: ");
    // Serial.print(gyro.gyro.x);
    // Serial.print(" \tY: ");
    // Serial.print(gyro.gyro.y);
    // Serial.print(" \tZ: ");
    // Serial.print(gyro.gyro.z);
    // Serial.println(" radians/s ");
    // Serial.println();

    display.print("Gyro: ");
    display.print(gyro.gyro.x);
    display.print(", ");
    display.print(gyro.gyro.y);
    display.print(", ");
    display.print(gyro.gyro.z);
    display.println(" radians/s ");

    display.display();

    // fade();
    // cycleColour();

    while (millis() - lastUpdate < 1000 / UPDATE_RATE_HZ)
    {
        delay(1);
    }
    lastUpdate = millis();
}

// put function definitions here:
int cycleColour()
{
    uint32_t currentColour = strip.getPixelColor(0);
    if (currentColour == 16121856) // Red
    {
        strip.setPixelColor(0, strip.Color(0, 255, 0)); // Green
        strip.show();
    }
    else if (currentColour == 62976) // Green
    {
        strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
        strip.show();
    }
    else
    {
        strip.setPixelColor(0, strip.Color(255, 0, 0)); // Red
        strip.show();
    }

    return 0;
}

int fade()
{
    int currentBrightness = strip.getBrightness();
    Serial.println(currentBrightness);

    if (currentBrightness < 251)
    {
        strip.setPixelColor(0, strip.Color(0, 0, 255)); // Blue
        strip.setBrightness(currentBrightness + 5);
        strip.show();
    }
    else
    {
        strip.setBrightness(0);
        strip.show();
    }

    return 0;
}
