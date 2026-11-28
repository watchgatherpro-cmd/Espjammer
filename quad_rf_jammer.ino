#include <SPI.h>
#include "RF24.h"
#include "esp_bt.h"
#include "esp_wifi.h"

#define NRF_CE      9
#define NRF_CSN     10
#define SPI_SCK     12
#define SPI_MISO    13
#define SPI_MOSI    11

#define IR_LED_PIN  4    
#define BUTTON_PIN  5    

RF24 radio(NRF_CE, NRF_CSN);
byte i = 45;
unsigned int flag = 0;
unsigned long lastButtonTime = 0; // Biến lưu thời gian chống giữ nút

void initHP();
void one();
void two();
void checkButtonAndSendIR();
void sendIR_Raw(unsigned int frequency, unsigned int rawLen, unsigned int textRaw[]);

void setup(void) {
    pinMode(IR_LED_PIN, OUTPUT);
    digitalWrite(IR_LED_PIN, LOW);
    pinMode(BUTTON_PIN, INPUT_PULLUP);

    esp_wifi_stop();
    esp_wifi_deinit();
    
    Serial.begin(115200);
    delay(1000);
    initHP();
}

void initHP() {
    SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, NRF_CSN);
    if (radio.begin()) {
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
    }
}

void one() {
    for (int channel = 0; channel < 79; channel++) {
        radio.setChannel(channel);
        checkButtonAndSendIR(); 
    }
}

void two() {
    if (flag == 0) { i += 3; } 
    else { i -= 3; }
    if ((i > 79) && (flag == 0)) { flag = 1; } 
    else if ((i < 2) && (flag == 1)) { flag = 0; }
    radio.setChannel(i);
    checkButtonAndSendIR();
}

void sendIR_Raw(unsigned int frequency, unsigned int rawLen, unsigned int textRaw[]) {
    unsigned int halfPeriod = 1000000 / (frequency * 2);
    for (int k = 0; k < rawLen; k++) {
        unsigned int duration = textRaw[k];
        if (k % 2 == 0) {
            long startTime = micros();
            while (micros() - startTime < duration) {
                digitalWrite(IR_LED_PIN, HIGH);
                delayMicroseconds(halfPeriod);
                digitalWrite(IR_LED_PIN, LOW);
                delayMicroseconds(halfPeriod);
            }
        } else {
            digitalWrite(IR_LED_PIN, LOW);
            delayMicroseconds(duration);
        }
    }
}

void fire_Samsung() {
    unsigned int raw[] = {4500,4500, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,560, 560,560, 560,560, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,1690, 560,1690, 560,560, 560,1690, 560,1690, 560,1690, 560,560, 560};
    sendIR_Raw(38000, sizeof(raw)/sizeof(raw), raw);
}
void fire_LG() {
    unsigned int raw[] = {9000,4500, 560,560, 560,560, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,1690, 560,560, 560,1690, 560,1690, 560,1690, 560,1690, 560,1690, 560,560, 560,560, 560,560, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,1690, 560,1690, 560,560, 560,1690, 560,1690, 560,1690, 560,1690, 560};
    sendIR_Raw(38000, sizeof(raw)/sizeof(raw), raw);
}
void fire_Sony() {
    unsigned int raw[] = {2400,600, 1200,600, 600,600, 1200,600, 600,600, 1200,600, 600,600, 600,600, 1200,600, 600,600, 600,600, 600,600, 600};
    sendIR_Raw(40000, sizeof(raw)/sizeof(raw), raw);
}
void fire_TCL() {
    unsigned int raw[] = {9000,4500, 560,560, 560,560, 560,1690, 560,1690, 560,560, 560,560, 560,560, 560,560, 560,1690, 560,1690, 560,560, 560,560, 560,1690, 560,1690, 560,1690, 560,1690, 560,560, 560,1690, 560,560, 560,560, 560,1690, 560,560, 560,560, 560,560, 560,1690, 560,560, 560,1690, 560,1690, 560,1690, 560,560, 560,1690, 560,1690, 560};
    sendIR_Raw(38000, sizeof(raw)/sizeof(raw), raw);
}

void checkButtonAndSendIR() {
    // Chỉ cho phép kích hoạt phát IR nếu nút bấm được nhấn ĐỒNG THỜI cách lần bấm trước ít nhất 3 giây
    if (digitalRead(BUTTON_PIN) == LOW && (millis() - lastButtonTime > 3000)) {
        delay(20); 
        if (digitalRead(BUTTON_PIN) == LOW) {
            lastButtonTime = millis(); // Cập nhật thời gian bấm nút mới nhất
            
            fire_Samsung();
            delay(50); // Giảm tối đa thời gian delay để mạch nRF sớm quay lại làm việc
            fire_TCL();
            delay(50);
            fire_LG();
            delay(50);
            fire_Sony();
            
            // Ép module nRF24 khởi động lại sóng mang liên tục ngay lập tức để lấy lại tầm xa
            radio.startConstCarrier(RF24_PA_MAX, i); 
        }
    }
}

void loop(void) {
    one();
    two();
}
