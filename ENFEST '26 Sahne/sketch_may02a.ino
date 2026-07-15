a#include <Arduino.h>
#include <U8g2lib.h>
#include "MIDIUSB.h"
#include <Wire.h>     // Sadece I2C Timeout ayarları için kaldı

U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

const char* amfiIsimleri[4] = {"CLN+",  "5150","EDG3", "SLDO"};

bool driveStates[4]  = {false, false, false, false};
bool chorusStates[4] = {false, false, false, false};
bool boostStates[4]  = {false, false, false, false};  

const byte driveCCs[4]  = {21, 23, 25, 27}; 
const byte chorusCCs[4] = {20, 22, 24, 26}; 

// --- WAH AYARLARI ---
const byte wahToggleCC = 50; 
const byte wahValueCC = 51;  

unsigned long sonWahZamani = 0;
byte wahGuncelleAraligi = 15; 
byte wahIndex = 0; 

const byte wahSinTablosu[128] = {
  63, 65, 67, 69, 71, 73, 75, 77, 79, 81, 83, 85, 87, 88, 90, 91, 
  93, 94, 96, 97, 98, 99, 100, 101, 102, 103, 104, 104, 105, 105, 105, 106, 
  106, 106, 105, 105, 105, 104, 104, 103, 102, 101, 100, 99, 98, 97, 96, 94, 
  93, 91, 90, 88, 87, 85, 83, 81, 79, 77, 75, 73, 71, 69, 67, 65, 
  63, 61, 59, 57, 55, 53, 51, 49, 47, 45, 43, 41, 39, 38, 36, 35, 
  33, 32, 30, 29, 28, 27, 26, 25, 24, 23, 22, 22, 21, 21, 21, 20, 
  20, 20, 21, 21, 21, 22, 22, 23, 24, 25, 26, 27, 28, 29, 30, 32, 
  33, 35, 36, 38, 39, 41, 43, 45, 47, 49, 51, 53, 55, 57, 59, 61
};

// Ekran bozulma yamasının zamanlayıcısı
unsigned long sonEkranYenileme = 0;
bool midiGonderildi = false;

void sendCC(byte channel, byte cc, byte value) {
  midiEventPacket_t event = {0x0B, (uint8_t)(0xB0 | (channel & 0x0F)), cc, value};
  MidiUSB.sendMIDI(event);
  midiGonderildi = true;
}

void sendPC(byte channel, byte pcNumber) {
  midiEventPacket_t event = {0x0C, (uint8_t)(0xC0 | (channel & 0x0F)), pcNumber, 0};
  MidiUSB.sendMIDI(event);
  midiGonderildi = true;
}

const byte butonlar[6] = {4, 5, 6, 7, 8, 9};
bool sonDurum[6];
unsigned long sonZaman[6];
const byte debounceMs = 40; 
const byte midiChannel = 0;

int sonAmfiNo = 0;

void ekranGuncelle() {
  Wire.clearWireTimeoutFlag(); // Olası bir I2C hatasını temizle
  u8g2.clearBuffer();
  
  if (sonAmfiNo >= 1 && sonAmfiNo <= 4) {
    int amfiIndex = sonAmfiNo - 1; 

    if (driveStates[amfiIndex]) {
      u8g2.drawBox(3, 0, 10, 40);       
      u8g2.setDrawColor(0);             
      u8g2.setFont(u8g2_font_10x20_tr);
      if(amfiIndex == 1)  
      {u8g2.drawStr(3, 22, "O");}
      else
      {u8g2.drawStr(3, 22, "D");}         
      u8g2.setDrawColor(1);             
    }

    if (chorusStates[amfiIndex]) {
      u8g2.drawBox(115, 0, 10, 40);
      u8g2.setDrawColor(0);             
      u8g2.setFont(u8g2_font_10x20_tr);
      if(amfiIndex == 0)  
      {u8g2.drawStr(115, 22, "C");}
      else
      {u8g2.drawStr(115, 22, "W");}         
      
      u8g2.setDrawColor(1);   
    }

     if (boostStates[amfiIndex]) {
      u8g2.drawBox(102, 0, 10, 40);
      u8g2.setDrawColor(0);             
      u8g2.setFont(u8g2_font_10x20_tr);  
      u8g2.drawStr(102, 22, "D");         
      u8g2.setDrawColor(1);   
    }

    u8g2.setFont(u8g2_font_logisoso28_tf); 
    u8g2.drawStr(21, 30, amfiIsimleri[amfiIndex]);
    
    u8g2.setFont(u8g2_font_8x13_tr);
    u8g2.drawStr(14, 10, "H"); u8g2.drawStr(92, 10, "H"); 
    u8g2.drawStr(14, 17, "H"); u8g2.drawStr(92, 17, "H"); 
    u8g2.drawStr(14, 24, "H"); u8g2.drawStr(92, 24, "H"); 
    u8g2.drawStr(14, 30, "H"); u8g2.drawStr(92, 30, "H");
  }
  
  u8g2.sendBuffer();
}

void amfiSecimiYap(byte presetNo, int basilanNo, byte boostCC) {
  int amfiIndex = basilanNo - 1;

  if (sonAmfiNo == basilanNo) {
    boostStates[amfiIndex] = !boostStates[amfiIndex];
    sendCC(midiChannel, boostCC, boostStates[amfiIndex] ? 127 : 0); 
  } else {
    sendPC(midiChannel, presetNo);
    MidiUSB.flush(); 
    delay(30); 

    sonAmfiNo = basilanNo;

    sendCC(midiChannel, driveCCs[amfiIndex], driveStates[amfiIndex] ? 127 : 0);
    sendCC(midiChannel, chorusCCs[amfiIndex], chorusStates[amfiIndex] ? 127 : 0);
    
    if (basilanNo == 4) {
      sendCC(midiChannel, wahToggleCC, boostStates[amfiIndex] ? 127 : 0);
    } else {
      sendCC(midiChannel, boostCC, boostStates[amfiIndex] ? 127 : 0);
    }
    
    MidiUSB.flush(); 
  }
  
  ekranGuncelle();
}

void setup() {
  Wire.begin();
  // I2C hattı 25ms cevap vermezse bekleme, yola devam et (Ekran kilitlenmesine karşı güvenli çözüm)
  Wire.setWireTimeout(25000, true); 
  Wire.clearWireTimeoutFlag();

  u8g2.begin();
  
  for (int i = 0; i < 6; i++) {
    pinMode(butonlar[i], INPUT_PULLUP);
    sonDurum[i] = digitalRead(butonlar[i]);
    sonZaman[i] = millis();
  }
}

void loop() {
  unsigned long simdi = millis();
  midiGonderildi = false;

  // --- EKRAN KORUMA YAMASI ---
  // Ekran donanımsal gürültüden bozulursa her 2 saniyede bir tazeler.
  if (simdi - sonEkranYenileme >= 2000) {
    sonEkranYenileme = simdi;
    ekranGuncelle();
  }

  for (int i = 0; i < 6; i++) {
    bool okunan = digitalRead(butonlar[i]);
    
    if (okunan != sonDurum[i] && simdi - sonZaman[i] >= debounceMs) {
      sonZaman[i] = simdi;
        
      switch (i) {
        case 0: 
          if (sonAmfiNo > 0) { 
            int idx = sonAmfiNo - 1;
            driveStates[idx] = !driveStates[idx];
            sendCC(midiChannel, driveCCs[idx], driveStates[idx] ? 127 : 0);
            ekranGuncelle();
          }
          break;
        case 1: 
          if (sonAmfiNo > 0) {
            int idx = sonAmfiNo - 1;
            chorusStates[idx] = !chorusStates[idx];
            sendCC(midiChannel, chorusCCs[idx], chorusStates[idx] ? 127 : 0); 
            ekranGuncelle();
          }
          break;
        case 2: amfiSecimiYap(3, 4, 43); break;
        case 3: amfiSecimiYap(1, 2, 42); break;
        case 4: amfiSecimiYap(2, 3, 41); break;
        case 5: amfiSecimiYap(0, 1, 40); break;
      }
      sonDurum[i] = okunan;
    }
  }

  // --- HIZLANDIRILMIŞ AUTO-WAH MANTIĞI ---
  if ((sonAmfiNo == 4 && chorusStates[3]) || (sonAmfiNo == 2 && chorusStates[1])) {
    if (simdi - sonWahZamani >= wahGuncelleAraligi) {
      sonWahZamani = simdi;
      
      byte wahDegeri = wahSinTablosu[wahIndex];
      sendCC(midiChannel, wahValueCC, wahDegeri);
      midiGonderildi = true; 
      
      wahIndex++;
      if (wahIndex >= 128) {
        wahIndex = 0;
      }
    }
  }

  if (midiGonderildi) MidiUSB.flush();
}
