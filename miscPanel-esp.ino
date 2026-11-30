#define INPUT_LATCH 1
#define INPUT_CLK 3
#define INPUT_DATA1 7
#define INPUT_DATA2 10
#define OUTPUT_CLK 4
#define OUTPUT_LOAD1 5
#define OUTPUT_DIN1 6
#define OUTPUT_LOAD2 20
#define OUTPUT_DIN2 21
#define DELAY 1

uint8_t digit_bytes[12] = {
  0b01111110,
  0b00110000,
  0b01101101,
  0b01111001,
  0b00110011,
  0b01011011,
  0b01011111,
  0b01110010,
  0b01111111,
  0b01111011,
  0b00000001,
  0b00000000
};  // 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, -, (blank)
// regarding leds: byte order is GPS/green/none/none/master warning/master caution/NAV1/NAV2
uint8_t i;
uint8_t value1 = 0;
uint8_t value2 = 0;
uint8_t last_value1 = 0;
uint8_t last_value2 = 0;
int8_t encoder_count = 0;
uint8_t tx_payload[4] = { 0, 0, 0, 0 };
uint8_t rx_payload[4];

static void hc595_write(uint8_t value) {
  digitalWrite(OUTPUT_LOAD2, 0);
  delay(1);
  shiftOut(OUTPUT_DIN2, OUTPUT_CLK, MSBFIRST, value);
  delay(1);
  digitalWrite(OUTPUT_LOAD2, 1);
  delay(1);
}
static void max7219_write(uint8_t addr, uint8_t dat) {
  digitalWrite(OUTPUT_LOAD1, 0);
  delay(1);
  shiftOut(OUTPUT_DIN1, OUTPUT_CLK, MSBFIRST, addr);
  shiftOut(OUTPUT_DIN1, OUTPUT_CLK, MSBFIRST, dat);
  delay(1);
  digitalWrite(OUTPUT_LOAD1, 1);
  delay(1); 
}
static void handle_received_byte(uint8_t received_byte) {
  uint8_t value = received_byte & 0b00111111;
  uint8_t id = (received_byte & 0b11000000) >> 6;
  if (id <= 2) {
    max7219_write(8 - id, digit_bytes[value]);
    max7219_write(5, 0);
    // digitalWrite(OUTPUT_LOAD1, 0);
    // delay(1);
    // digitalWrite(OUTPUT_LOAD1, 1);
    // delay(1);
  } else {
    hc595_write((value & 0b110000) << 2 | value);  //ooxxoooo
  }
}
void setup() {
  Serial.begin(115200);
  pinMode(INPUT_CLK, OUTPUT);
  pinMode(INPUT_LATCH, OUTPUT);
  pinMode(OUTPUT_CLK, OUTPUT);
  pinMode(OUTPUT_LOAD1, OUTPUT);
  pinMode(OUTPUT_DIN1, OUTPUT);
  pinMode(OUTPUT_LOAD2, OUTPUT);
  pinMode(OUTPUT_DIN2, OUTPUT);
  pinMode(INPUT_DATA1, INPUT);
  pinMode(INPUT_DATA2, INPUT);
  hc595_write(0b11111111);
  hc595_write(0);
  max7219_write(0x0c, 0x00);
  max7219_write(0x0c, 0x01);
  max7219_write(0x09, 0x00);
  max7219_write(0x0a, 0x0c);
  max7219_write(0x0b, 0x07);
  max7219_write(0x0f, 0x00);
  max7219_write(8, 0);
  max7219_write(7, 0);
  max7219_write(6, 0);
  max7219_write(5, 0);
  max7219_write(4, 0);
  max7219_write(3, 0);
  max7219_write(2, 0);
  max7219_write(1, 0);
  delay(100);

  digitalWrite(INPUT_LATCH, 0);
  digitalWrite(INPUT_LATCH, 1);
  for (i = 0; i < 8; i++) {
    last_value1 = last_value1 | (digitalRead(INPUT_DATA1) << i);
    last_value2 = last_value2 | (digitalRead(INPUT_DATA2) << i);
    digitalWrite(INPUT_CLK, 1);
    digitalWrite(INPUT_CLK, 0);
  }
}
void loop() {
  while (Serial.available()) {
    handle_received_byte(Serial.read());
  }
  value1 = 0;
  value2 = 0;
  digitalWrite(INPUT_LATCH, 0);
  digitalWrite(INPUT_LATCH, 1);
  for (i = 0; i < 8; i++) {
    value1 = value1 | (digitalRead(INPUT_DATA1) << i);
    value2 = value2 | (digitalRead(INPUT_DATA2) << i);
    digitalWrite(INPUT_CLK, 1);
    digitalWrite(INPUT_CLK, 0);
  }
  switch (((last_value2 >> 6) << 2) + (value2 >> 6)) {
    case 0b1100:
    case 0b1000:
    case 0b0001:
    case 0b0111:
      encoder_count++;
      break;
    case 0b1101:
    case 0b0100:
    case 0b0010:
    case 0b1011:
      encoder_count--;
      break;
  }
  tx_payload[0] = value1 & (value1 ^ last_value1);
  tx_payload[1] = (value2 & (value2 ^ last_value2)) & 0b00111111;
  tx_payload[2] = (~value1) & (value1 ^ last_value1);
  tx_payload[3] = ((~value2) & (value2 ^ last_value2)) & 0b00111111;
  if (encoder_count == 4) {
    tx_payload[1] = 0b01000000 | tx_payload[1];
    encoder_count = 0;
  } else if (encoder_count == -4) {
    tx_payload[1] = 0b10000000 | tx_payload[1];
    encoder_count = 0;
  }
  last_value1 = value1;
  last_value2 = value2;
  if (tx_payload[0] + tx_payload[1] + tx_payload[2] + tx_payload[3] > 0) {
    Serial.write(tx_payload, 4);
  }
  delay(1);
}
