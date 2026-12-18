#include <Wire.h>
#include "arduinoFFT.h"

const uint8_t ADDR = 0x53;
const uint8_t ledPins[4] = {32, 33, 25, 26};

const uint16_t N = 128;
const double SAMPLING_FREQ = 800.0;

const double bandMin[4] = {25.0, 45.0, 80.0, 100.0};
const double bandMax[4] = {150.0, 220.0, 400.0, 500.0};
const double TEPE_ESIK  = 100.0;

double vReal[N];
double vImag[N];
double smoothBand[4] = {0, 0, 0, 0};

ArduinoFFT<double> FFT = ArduinoFFT<double>(vReal, vImag, N, SAMPLING_FREQ);

const uint8_t bandStart[4] = {1, 5, 16, 33};
const uint8_t bandEnd[4]   = {4, 15, 32, 63};

void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

uint8_t readReg(uint8_t reg) {
  Wire.beginTransmission(ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(ADDR, (uint8_t)1);
  if (Wire.available()) return Wire.read();
  return 0;
}

void calibrate() {
  writeReg(0x1E, 0x00);
  writeReg(0x1F, 0x00);
  writeReg(0x20, 0x00);
  delay(20);

  long sumX = 0, sumY = 0, sumZ = 0;
  for (int i = 0; i < 100; i++) {
    Wire.beginTransmission(ADDR);
    Wire.write(0x32);
    Wire.endTransmission(false);
    Wire.requestFrom(ADDR, (uint8_t)6);

    if (Wire.available() == 6) {
      uint8_t x0 = Wire.read(), x1 = Wire.read();
      uint8_t y0 = Wire.read(), y1 = Wire.read();
      uint8_t z0 = Wire.read(), z1 = Wire.read();
      sumX += (int16_t)((x1 << 8) | x0);
      sumY += (int16_t)((y1 << 8) | y0);
      sumZ += (int16_t)((z1 << 8) | z0);
    }
    delay(2);
  }

  writeReg(0x1E, (uint8_t)(int8_t)(-round((sumX / 100.0) / 4.0)));
  writeReg(0x1F, (uint8_t)(int8_t)(-round((sumY / 100.0) / 4.0)));
  writeReg(0x20, (uint8_t)(int8_t)(-round(((sumZ / 100.0) - 256.0) / 4.0)));
}

void testLEDs() {
  for (int i = 0; i < 4; i++) {
    for (int p = 0; p <= 255; p += 15) {
      analogWrite(ledPins[i], p);
      delay(10);
    }
    analogWrite(ledPins[i], 0);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(21, 22);
  Wire.setClock(400000);

  Serial.printf("DEVID: 0x%02X\n", readReg(0x00));

  writeReg(0x2C, 0x0D); // BW_RATE: 800 Hz
  writeReg(0x31, 0x08); // DATA_FORMAT: Full-Res ±2g
  writeReg(0x2D, 0x08); // POWER_CTL: Measure mode
  delay(50);

  calibrate();

  for (int i = 0; i < 4; i++) {
    pinMode(ledPins[i], OUTPUT);
    analogWrite(ledPins[i], 0);
  }
  testLEDs();
}

void loop() {
  unsigned long hedef = micros();

  for (int i = 0; i < N; i++) {
    while (micros() - hedef < 1250) {}
    hedef += 1250;

    Wire.beginTransmission(ADDR);
    Wire.write(0x36); // DATAZ0
    Wire.endTransmission(false);
    Wire.requestFrom(ADDR, (uint8_t)2);

    if (Wire.available() == 2) {
      uint8_t z0 = Wire.read();
      uint8_t z1 = Wire.read();
      vReal[i] = (double)((int16_t)((z1 << 8) | z0));
    } else {
      vReal[i] = 0;
    }
    vImag[i] = 0.0;
  }

  FFT.dcRemoval();
  FFT.windowing(FFTWindow::Hamming, FFTDirection::Forward);
  FFT.compute(FFTDirection::Forward);
  FFT.complexToMagnitude();

  double tepeFrekans = 0, tepeGenlik = 0;
  FFT.majorPeak(&tepeFrekans, &tepeGenlik);
  if (tepeGenlik < TEPE_ESIK) tepeFrekans = 0.0;
  
  int pwmVal[4];
  for (int b = 0; b < 4; b++) {
    double peak = 0;
    for (int k = bandStart[b]; k <= bandEnd[b]; k++) {
      if (vReal[k] > peak) peak = vReal[k];
    }

    smoothBand[b] = (smoothBand[b] * 0.60) + (peak * 0.40);

    double oran = (smoothBand[b] - bandMin[b]) / (bandMax[b] - bandMin[b]);
    oran = constrain(oran, 0.0, 1.0);

    pwmVal[b] = (int)(oran * oran * 255.0);
    analogWrite(ledPins[b], pwmVal[b]);
  }

  Serial.printf("PWM: [%3d, %3d, %3d, %3d] | Ham: B1:%.0f B2:%.0f B3:%.0f B4:%.0f | Tepe: %.1f Hz\n",
                pwmVal[0], pwmVal[1], pwmVal[2], pwmVal[3],
                smoothBand[0], smoothBand[1], smoothBand[2], smoothBand[3],
                tepeFrekans);
}
