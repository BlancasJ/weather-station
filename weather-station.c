// Meteorological Station - Weather Station Network
// PIC18F4550 + ESP8266 + DHT11 + DS18B20 + BMP180 + UV Sensor
// Course: Computer Network - Professor: Angel Pech
// Team: Freddy Barredo, Jorge Blancas, Josmar Villanueva
// Universidad Politecnica de Yucatan - September 2019

#include <18f4550.h>
#device adc=10
#fuses PLL1, nomclr, nowdt, intrc, cpudiv1
#use delay(clock=8000000)
#use rs232(uart1, baud=9600)

// LCD Pin Definitions
#define LCD_ENABLE_PIN PIN_D0
#define LCD_RS_PIN     PIN_D1
#define LCD_RW_PIN     PIN_D2
#define LCD_DATA4      PIN_D4
#define LCD_DATA5      PIN_D5
#define LCD_DATA6      PIN_D6
#define LCD_DATA7      PIN_D7
#include <lcd.c>

// Sensor Libraries
#include "DHT11.c"
#include "ds18b20.c"
#include "bmp180.c"
#include "esp8266.c"

// Sensor Variables
float mean_temperature = 0.0;
float temperature_ds18b20 = 0.0;
float pressure_bmp180 = 0.0;
float temperature_dht11 = 0.0;
float humidity_dht11 = 0.0;
float temperature_bmp180 = 0.0;
float uv = 0.0;
float battery = 0.0;

// Timing
int16 millis_count = 0;
int state1 = 0;
int16 previous_millis1 = 0;
int state2 = 0;
int16 previous_millis2 = 0;

// Sampling
#define SAMPLES 1024
float uv_samples[SAMPLES];
float temp_ds18b20_samples[SAMPLES];
float temp_dht11_samples[SAMPLES];
float temp_bmp180_samples[SAMPLES];
float humidity_samples[SAMPLES];
float pressure_samples[SAMPLES];

// WiFi Configuration
#define SSID     "NETWORK_NAME"
#define PASSWORD "PASSWORD"
#define THINGSPEAK_API_KEY "YOUR_API_KEY"
#define WEBHOST  "weathermerida.000webhostapp.com"

#int_timer0
void timer_tick()
{
   millis_count++;
   set_timer0(0xD535);
}

// Read all sensors and accumulate samples
void read_sensors(int i)
{
   // DS18B20 - Digital temperature (1-Wire)
   temperature_ds18b20 = ds18b20_read();
   temp_ds18b20_samples[i] = temperature_ds18b20;

   // DHT11 - Temperature and humidity
   DHT11_init();
   int8 state = get_data();
   if (state == 0)
   {
      temperature_dht11 = (float)values[2] + (float)values[3] / 10.0;
      humidity_dht11 = (float)values[0] + (float)values[1] / 10.0;
   }
   temp_dht11_samples[i] = temperature_dht11;
   humidity_samples[i] = humidity_dht11;

   // BMP180 - Temperature and pressure
   bmp180_read(&temperature_bmp180, &pressure_bmp180);
   temp_bmp180_samples[i] = temperature_bmp180;
   pressure_samples[i] = pressure_bmp180;

   // UV Sensor - Analog read
   set_adc_channel(0);
   delay_ms(1);
   int16 uv_raw = read_adc();
   uv = uv_raw * (5.0 / 1023.0);
   uv_samples[i] = uv;
}

// Calculate averages from samples
void calculate_averages()
{
   float sum_temp_ds = 0, sum_temp_dht = 0, sum_temp_bmp = 0;
   float sum_humidity = 0, sum_pressure = 0, sum_uv = 0;

   for (int16 i = 0; i < SAMPLES; i++)
   {
      sum_temp_ds += temp_ds18b20_samples[i];
      sum_temp_dht += temp_dht11_samples[i];
      sum_temp_bmp += temp_bmp180_samples[i];
      sum_humidity += humidity_samples[i];
      sum_pressure += pressure_samples[i];
      sum_uv += uv_samples[i];
   }

   temperature_ds18b20 = sum_temp_ds / SAMPLES;
   temperature_dht11 = sum_temp_dht / SAMPLES;
   temperature_bmp180 = sum_temp_bmp / SAMPLES;
   humidity_dht11 = sum_humidity / SAMPLES;
   pressure_bmp180 = sum_pressure / SAMPLES;
   uv = sum_uv / SAMPLES;

   // Average the 3 temperature readings
   mean_temperature = (temperature_ds18b20 + temperature_dht11 + temperature_bmp180) / 3.0;
}

// Send data to ThingSpeak
void send_to_thingspeak()
{
   char request[200];

   esp_send_at("AT+CIPSTART=\"TCP\",\"api.thingspeak.com\",80", 3000);

   sprintf(request,
      "GET /update?api_key=%s&field1=%f&field2=%f&field3=%f&field4=%f&field5=%f&field6=%f&field7=%f HTTP/1.0\r\nHost: api.thingspeak.com\r\n\r\n",
      THINGSPEAK_API_KEY,
      mean_temperature,
      temperature_ds18b20,
      temperature_dht11,
      temperature_bmp180,
      humidity_dht11,
      pressure_bmp180,
      uv);

   printf("AT+CIPSEND=%u\r\n", strlen(request));
   delay_ms(500);
   printf("%s", request);
   delay_ms(3000);

   esp_send_at("AT+CIPCLOSE", 1000);
}

// Send data to own web server
void send_to_webhost()
{
   char request[200];

   printf("AT+CIPSTART=\"TCP\",\"%s\",80\r\n", WEBHOST);
   delay_ms(3000);

   sprintf(request,
      "GET /update.php?temp=%f&humidity=%f&pressure=%f&uv=%f&tempDS=%f&tempDHT=%f&tempBMP=%f HTTP/1.0\r\nHost: %s\r\n\r\n",
      mean_temperature,
      humidity_dht11,
      pressure_bmp180,
      uv,
      temperature_ds18b20,
      temperature_dht11,
      temperature_bmp180,
      WEBHOST);

   printf("AT+CIPSEND=%u\r\n", strlen(request));
   delay_ms(500);
   printf("%s", request);
   delay_ms(3000);

   esp_send_at("AT+CIPCLOSE", 1000);
}

void main()
{
   // Timer setup for millis counter
   setup_timer_0(RTCC_INTERNAL | RTCC_DIV_128);
   set_timer0(0xD535);
   enable_interrupts(int_timer0);
   enable_interrupts(GLOBAL);

   // ADC setup for UV sensor
   setup_adc(ADC_CLOCK_INTERNAL);
   setup_adc_ports(AN0);

   // LCD init
   lcd_init();
   printf(lcd_putc, "\fWeather Station\nStarting...");
   delay_ms(2000);

   // WiFi init
   esp_send_at("AT", 1000);
   esp_send_at("AT+CWMODE=1", 1000);
   printf("AT+CWJAP=\"%s\",\"%s\"\r\n", SSID, PASSWORD);
   delay_ms(5000);

   printf(lcd_putc, "\fWiFi Connected");
   delay_ms(1000);

   while(true)
   {
      // Collect samples
      printf(lcd_putc, "\fSampling...");
      for (int16 i = 0; i < SAMPLES; i++)
      {
         read_sensors(i);
         delay_ms(5);
      }

      // Calculate averages
      calculate_averages();

      // Display on LCD
      printf(lcd_putc, "\fT:%3.1fC H:%3.1f%%", mean_temperature, humidity_dht11);
      lcd_gotoxy(1, 2);
      printf(lcd_putc, "P:%4.0fhPa UV:%1.1f", pressure_bmp180, uv);

      // Send to both servers
      send_to_thingspeak();
      delay_ms(1000);
      send_to_webhost();

      // Wait ~1 minute before next reading
      delay_ms(50000);
   }
}
