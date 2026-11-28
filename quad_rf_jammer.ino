#include <SPI.h>
#include "RF24.h"
#include "esp_bt.h"
#include "esp_wifi.h"

// === دبابيس آمنة في ESP32-S3 ===
#define NRF_CE      4     // تم التغيير من 9 إلى 4
#define NRF_CSN     5     // تم التغيير من 10 إلى 5
#define SPI_SCK     12
#define SPI_MISO    13
#define SPI_MOSI    11

RF24 radio(NRF_CE, NRF_CSN);
byte i = 45;
unsigned int flag = 0;

void setup(void) {
    Serial.begin(115200);
    delay(1000);
    
    // إيقاف الواي فاي والبلوتوث لتجنب التعارض
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_bt_controller_disable();
    
    Serial.println("Starting Jammer...");
    initHP();
}

void initHP() {
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, NRF_CSN);
    
    if (radio.begin()) {
        Serial.println("Radio Initialized OK!");
        delay(200);
        radio.setAutoAck(false);
        radio.stopListening();
        radio.setRetries(0, 0);
        radio.setPayloadSize(5); 
        radio.setAddressWidth(3); 
        radio.setPALevel(RF24_PA_MAX, true); 
        radio.setDataRate(RF24_2MBPS); 
        radio.setCRCLength(RF24_CRC_DISABLED); 
        radio.startConstCarrier(RF24_PA_MAX, i);
        Serial.println("Jamming Started on Channel 45");
    } else {
        Serial.println("Radio Failed to Initialize! Check Wiring!");
    }
}

void loop(void) {
    if (flag == 0) { i += 3; } 
    else { i -= 3; }
    
    if ((i > 79) && (flag == 0)) { flag = 1; } 
    else if ((i < 2) && (flag == 1)) { flag = 0; }
    
    radio.setChannel(i);
    delayMicroseconds(100); // تأخير بسيط جداً للسماح للراديو بالتبديل
}
