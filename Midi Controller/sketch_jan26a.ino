#include <Arduino.h>
#include <U8g2lib.h>
#include "MIDIUSB.h"
#include <Wire.h>     // Sadece I2C Timeout ayarları için kaldı

U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

const char* amfiIsimleri[4] = {"CLN+",  "5150","EDG3", "SLDO"};

bool driveStates[4]  = {true, true, true, false};
bool chorusStates[4] = {false, false, false, false};
bool boostStates[4]  = {true, true, true, false};  

const byte driveCCs[4]  = {21, 23, 25, 27}; 
const byte chorusCCs[4] = {20, 22, 24, 26}; 

// --- WAH AYARLARI ---
const byte wahToggleCC = 50; 
const byte wahValueCC = 51;  

unsigned long sonWahZamani = 0;
byte wahGuncelleAraligi = 12; 
byte wahIndex = 0; 

const byte wahSinTablosu[128] = {
  84, 86, 88, 90, 92, 94, 96, 98, 100, 102, 104, 106, 108, 109, 111, 113,
  114, 116, 117, 118, 120, 121, 122, 123, 124, 124, 125, 126, 126, 127, 127, 127,
  127, 127, 127, 127, 126, 126, 125, 124, 124, 123, 122, 121, 120, 118, 117, 116,
  114, 113, 111, 109, 108, 106, 104, 102, 100, 98, 96, 94, 92, 90, 88, 86,
  84, 81, 79, 77, 75, 73, 71, 69, 67, 65, 63, 61, 59, 58, 56, 54,
  53, 51, 50, 49, 47, 46, 45, 44, 43, 43, 42, 41, 41, 40, 40, 40,
  40, 40, 40, 40, 41, 41, 42, 43, 43, 44, 45, 46, 47, 49, 50, 51,
  53, 54, 56, 58, 59, 61, 63, 65, 67, 69, 71, 73, 75, 77, 79, 81
};

// --- EKRAN ZAMANLAYICILARI ---
unsigned long sonEkranYenileme = 0;
// İteratif hızlı yenileme için eklendi:
byte kalanHizliGuncelleme = 0;
unsigned long sonHizliGuncellemeZamani = 0;
const int hizliGuncellemeAraligi = 20; // 20ms arayla ateşleyecek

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

// Yeni İteratif Tetikleyici Fonksiyon
void ekranYenilemeyiBaslat() {
  ekranGuncelle(); // Anında ilk tepkiyi ver (1. yazım)
  kalanHizliGuncelleme = 8; // Loop içinde 4 kere daha tetiklensin (Garanti olsun)
  sonHizliGuncellemeZamani = millis();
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
  
  // Normal ekranGuncelle yerine yeni iteratif fonksiyonu çağırıyoruz
  ekranYenilemeyiBaslat();
}

void setup() {
 Wire.begin();
  
  Wire.setWireTimeout(50000, true); 
  Wire.clearWireTimeoutFlag();

  u8g2.begin();
  
  u8g2.setBusClock(400000);
  for (int i = 0; i < 6; i++) {
    pinMode(butonlar[i], INPUT_PULLUP);
    sonDurum[i] = digitalRead(butonlar[i]);
    sonZaman[i] = millis();
  }
}

void loop() {
  unsigned long simdi = millis();
  midiGonderildi = false;

  // --- EKRAN KORUMA YAMASI (Genel 2 Saniyelik Güvenlik Ağı) ---
  if (simdi - sonEkranYenileme >= 2000) {
    sonEkranYenileme = simdi;
    ekranGuncelle();
  }

  // --- HIZLI EKRAN YENİLEME (BURST) MANTIĞI ---
  // Eğer geride kalan iteratif güncellemeler varsa, auto-wah'ı bozmadan aralara sıkıştırır
  if (kalanHizliGuncelleme > 0) {
    if (simdi - sonHizliGuncellemeZamani >= hizliGuncellemeAraligi) {
      sonHizliGuncellemeZamani = simdi;
      ekranGuncelle();
      kalanHizliGuncelleme--;
    }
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
            ekranYenilemeyiBaslat(); // İteratif güncelleme eklendi
          }
          break;
        case 1: 
          if (sonAmfiNo > 0) {
            int idx = sonAmfiNo - 1;
            chorusStates[idx] = !chorusStates[idx];
            sendCC(midiChannel, chorusCCs[idx], chorusStates[idx] ? 127 : 0); 
            ekranYenilemeyiBaslat(); // İteratif güncelleme eklendi
          }
          break;
        // Çift ekranGuncelle çağırmasını önlemek için sondaki gereksiz çağrıları temizledim
        // (Çünkü amfiSecimiYap fonksiyonunun içi zaten ekranYenilemeyiBaslat'ı çağırıyor)
        case 2: amfiSecimiYap(3, 4, 43); break;
        case 3: amfiSecimiYap(2, 2, 42); break;
        case 4: amfiSecimiYap(1, 3, 41); break;
        case 5: amfiSecimiYap(0, 1, 40); break;
      }
      sonDurum[i] = okunan;
    }
  }

  // --- HIZLANDIRILMIŞ AUTO-WAH MANTIĞI ---
  if ((sonAmfiNo == 4 && chorusStates[3]) || (sonAmfiNo == 2 && chorusStates[1]) || (sonAmfiNo == 3 && chorusStates[2])) {
    if (simdi - sonWahZamani >= wahGuncelleAraligi) {
      sonWahZamani = simdi;
      
      byte wahDegeri = (wahSinTablosu[wahIndex]-35)*1.38;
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
