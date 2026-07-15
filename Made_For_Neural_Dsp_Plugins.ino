#include <Arduino.h>
#include <U8g2lib.h>
#include "MIDIUSB.h"

U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

const char* amfiIsimleri[4] = {"ATEUS", "RABEA", "MORGAN", "SOLDANO"};

// Her amfi için bağımsız pedal durumları
bool driveStates[4]  = {true, true, true, true};
bool chorusStates[4] = {true, true, true, true};
bool boostStates[4]  = {true, true, true, true};

// --- YENİ: Her amfi için farklı Drive ve Chorus CC Numaraları ---
// Sırasıyla: Amfi 1, Amfi 2, Amfi 3, Amfi 4
const byte driveCCs[4]  = {21, 23, 25, 27}; 
const byte chorusCCs[4] = {20, 22, 24, 26}; 

bool midiGonderildi = false;

void sendCC(byte channel, byte cc, byte value) {
  midiEventPacket_t event = {0x0B, (uint8_t)(0xB0 | (channel & 0x0F)), cc, value};
  MidiUSB.sendMIDI(event);
  midiGonderildi = true;
}

const byte butonlar[6] = {4, 5, 6, 7, 8, 9};
bool sonDurum[6];
unsigned long sonZaman[6];
const unsigned long debounceMs = 40;
const byte midiChannel = 0;

int sonAmfiNo = 0;

void ekranGuncelle() {
  u8g2.clearBuffer();
  
  if (sonAmfiNo >= 1 && sonAmfiNo <= 4) {
    int amfiIndex = sonAmfiNo - 1; 

    // Sol ve Sağ Slot Göstergeleri
    u8g2.setFont(u8g2_font_logisoso20_tf);
    if (!driveStates[amfiIndex]) u8g2.drawBox(3, 0, 10, 30);
    if (!chorusStates[amfiIndex]) u8g2.drawBox(115, 0, 10, 30);

    // Ana Amfi İsmi
    u8g2.setFont(u8g2_font_logisoso28_tf); 
    u8g2.drawStr(13, 30, amfiIsimleri[amfiIndex]);
      
    // Özel Göstergeler
  
      
    // Boost Durumu
    if (boostStates[amfiIndex]) {
      u8g2.drawBox(102, 0, 10, 30);
    }
  }
  
  u8g2.sendBuffer();
}   

void amfiSecimiYap(byte aktifCC, byte k1, byte k2, byte k3, int basilanNo, byte boostCC) {
  int amfiIndex = basilanNo - 1;

  if (sonAmfiNo == basilanNo) {
    // Aynı amfiye tekrar basıldıysa BOOST'u aç/kapat
    boostStates[amfiIndex] = !boostStates[amfiIndex];
    sendCC(midiChannel, boostCC, boostStates[amfiIndex] ? 127 : 1);
  } else {
    // Farklı amfiye geçiş
    sendCC(midiChannel, aktifCC, 1);
    sendCC(midiChannel, k1, 127);
    sendCC(midiChannel, k2, 127);
    sendCC(midiChannel, k3, 127);

    sonAmfiNo = basilanNo;

    // YENİ GEÇİLEN AMFİNİN HAFIZADAKİ DURUMLARINI KENDİ ÖZEL CC'LERİ İLE GÖNDER
    sendCC(midiChannel, driveCCs[amfiIndex], driveStates[amfiIndex] ? 1 : 127);
    sendCC(midiChannel, chorusCCs[amfiIndex], chorusStates[amfiIndex] ? 1 : 127);
    sendCC(midiChannel, boostCC, boostStates[amfiIndex] ? 127 : 1);
  }
  
  ekranGuncelle();
}

void setup() {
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

  for (int i = 0; i < 6; i++) {
    bool okunan = digitalRead(butonlar[i]);
    
    if (okunan != sonDurum[i] && simdi - sonZaman[i] >= debounceMs) {
      sonZaman[i] = simdi;
      

        
        if (i == 0) { // DRIVE BUTONU
          if (sonAmfiNo > 0) { 
            int idx = sonAmfiNo - 1;
            driveStates[idx] = !driveStates[idx];
            // O anki amfiye ait CC mesajını gönder
            sendCC(midiChannel, driveCCs[idx], driveStates[idx] ? 1 : 127);
            ekranGuncelle();
          }
        }
        else if (i == 1) { // CHORUS BUTONU
          if (sonAmfiNo > 0) {
            int idx = sonAmfiNo - 1;
            chorusStates[idx] = !chorusStates[idx];
            // O anki amfiye ait CC mesajını gönder
            sendCC(midiChannel, chorusCCs[idx], chorusStates[idx] ? 1 : 127);
            ekranGuncelle();
          }
        }
        else if (i == 2) { // Buton 3 -> Amfi 4 (SLDN)
          amfiSecimiYap(13, 14, 15, 16, 4, 43); 
        }
        else if (i == 3) { // Buton 4 -> Amfi 2 (5150)
          amfiSecimiYap(14, 13, 15, 16, 2, 42); 
        }
        else if (i == 4) { // Buton 5 -> Amfi 3 (VOX)
          amfiSecimiYap(15, 13, 14, 16, 3, 41); 
        }
        else if (i == 5) { // Buton 6 -> Amfi 1 (EDGE)
          amfiSecimiYap(16, 14, 15, 13, 1, 40); 
        }
      
      sonDurum[i] = okunan;
    }
  }
  if (midiGonderildi) MidiUSB.flush();
}
