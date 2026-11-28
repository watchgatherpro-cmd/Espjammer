#include <SPI.h>
#include "RF24.h"
#include "esp_bt.h"
#include "esp_wifi.h"

// === دبابيس ESP32-S3 الآمنة ===
#define NRF_CE      4
#define NRF_CSN     5
#define SPI_SCK     12
#define SPI_MISO    13
#define SPI_MOSI    11

// === إنشاء كائن الراديو ===
RF24 radio(NRF_CE, NRF_CSN);

// === متغيرات التشويش ===
volatile bool isJamming = false;
unsigned long lastPrintTime = 0;
unsigned long hopCount = 0;

void setup(void) {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n--- ESP32-S3 Full Spectrum Jammer ---");
    
    // إيقاف الواي فاي والبلوتوث لتجنب التعارض
    esp_wifi_stop();
    esp_wifi_deinit();
    esp_bt_controller_disable();
    
    // تهيئة الراديو
    initRadio();
}

void initRadio() {
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, NRF_CSN);
    
    if (radio.begin()) {
        Serial.println("Radio Initialized OK!");
        delay(200);
        
        // إعدادات التشويش الأقوى
        radio.setAutoAck(false);
        radio.stopListening();
        radio.setRetries(0, 0);
        radio.setPayloadSize(32);        // أكبر حجم حمولة
        radio.setAddressWidth(3);        // عنوان عشوائي
        radio.setPALevel(RF24_PA_MAX, true); // أقصى طاقة إرسال
        radio.setDataRate(RF24_2MBPS);   // أعلى سرعة
        radio.setCRCLength(RF24_CRC_DISABLED); // تعطيل فحص الأخطاء
        
        // بدء التشويش الأولي
        radio.startConstCarrier(RF24_PA_MAX, 45);
        isJamming = true;
        
        Serial.println("Full Spectrum Jamming Started!");
        Serial.println("Hopping through all 126 channels...");
    } else {
        Serial.println("Radio Failed to Initialize! Check Wiring!");
    }
}

void loop(void) {
    if (!isJamming) return;
    
    // القفز العشوائي السريع بين جميع القنوات
    uint8_t randomChannel = random(0, 125); 
    radio.setChannel(randomChannel);
    hopCount++;
    
    // طباعة حالة النظام كل ثانية
    if (millis() - lastPrintTime > 1000) {
        Serial.print("Jamming active | Channels Hopped: ");
        Serial.println(hopCount);
        lastPrintTime = millis();
        hopCount = 0;
    }
    
    // تأخير دقيق جداً (ميكروثانية) لترك مجال للراديو للتبديل
    delayMicroseconds(100); 
}
