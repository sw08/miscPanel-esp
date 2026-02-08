#define INPUT_LATCH 1
#define INPUT_CLK 3
#define INPUT_DATA1 7
#define INPUT_DATA2 10
#define OUTPUT_CLK 4
#define OUTPUT_LOAD 5
#define OUTPUT_DIN 6
#define DELAY 1
static const char *TAG = "SERIAL_CLIENT";
uint8_t digit_bytes[10] = {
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
};  // 0, 1, 2, 3, 4, 5, 6, 7, 8, 9
// regarding leds: byte order is NAV2/none/master caution/NAV1/mnm green/none/master warning/GPS
uint8_t i;
uint8_t value1 = 0;
uint8_t value2 = 0;
uint8_t last_value1 = 0;
uint8_t last_value2 = 0;
int8_t encoder_count = 0;
uint8_t payload[4] = { 0, 0, 0, 0 };

static void max7219_write(uint8_t addr, uint8_t dat) {
  uint8_t i;
  digitalWrite(OUTPUT_LOAD, 0);
  for (i = 8; i >= 1; i--) {
    digitalWrite(OUTPUT_CLK, 0);
    digitalWrite(OUTPUT_DIN, (addr & 0x80) != 0);
    digitalWrite(OUTPUT_CLK, 1);
    addr = addr << 1;
  }
  for (i = 8; i >= 1; i--) {
    digitalWrite(OUTPUT_CLK, 0);
    digitalWrite(OUTPUT_DIN, (dat & 0x80) != 0);
    digitalWrite(OUTPUT_CLK, 1);
    dat = dat << 1;
  }
  digitalWrite(OUTPUT_LOAD, 1);
  digitalWrite(OUTPUT_LOAD, 0);
  digitalWrite(OUTPUT_LOAD, 1);
}
static void handle_received_byte(uint8_t received_byte) {
  uint8_t value = received_byte & 0b00111111;
  uint8_t id = (received_byte & 0b11000000) >> 6;
  if (id <= 2) {
    max7219_write(8 - id, digit_bytes[value]);
  } else {
    max7219_write(4, value | ((0b00000100 & value) << 5));
  }
}
void setup() {
  Serial.begin(9600);
  pinMode(INPUT_CLK, OUTPUT);
  pinMode(INPUT_LATCH, OUTPUT);
  pinMode(OUTPUT_CLK, OUTPUT);
  pinMode(OUTPUT_LOAD, OUTPUT);
  pinMode(OUTPUT_DIN, OUTPUT);
  pinMode(INPUT_DATA1, INPUT);
  pinMode(INPUT_DATA2, INPUT);
  max7219_write(0x09, 0x00);
  max7219_write(0x0a, 0x0A);
  max7219_write(0x0b, 0x07);
  max7219_write(0x0c, 0x01);
  max7219_write(0x0f, 0x00);
  max7219_write(8, 0);
  max7219_write(7, 0);
  max7219_write(6, 0);
  max7219_write(5, 0);
  max7219_write(4, 0);
  max7219_write(3, 0);
  max7219_write(2, 0);
  max7219_write(1, 0);
  for (int i = 9; i >= 0; i--) {
    max7219_write(8, i);
  }
  digitalWrite(INPUT_LATCH, 0);
  digitalWrite(INPUT_LATCH, 1);
  for (i = 0; i < 8; i++) {
    last_value1 = last_value1 | (digitalRead(INPUT_DATA1) << i);
    last_value2 = last_value2 | (digitalRead(INPUT_DATA2) << i);
    digitalWrite(INPUT_CLK, 1);
    digitalWrite(INPUT_CLK, 0);
  }
  Serial.println("initialized");
}
void loop() {
  if (Serial.available()) {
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
  payload[0] = value1 & (value1 ^ last_value1);
  payload[1] = (value2 & (value2 ^ last_value2)) & 0b00111111;
  payload[2] = (~value1) & (value1 ^ last_value1);
  payload[3] = ((~value2) & (value2 ^ last_value2)) & 0b00111111;
  if (encoder_count == 4) {
    payload[1] = 0b01000000 | payload[1];
    encoder_count = 0;
  } else if (encoder_count == -4) {
    payload[1] = 0b10000000 | payload[1];
    encoder_count = 0;
  }
  last_value1 = value1;
  last_value2 = value2;
  if (payload[0] + payload[1] + payload[2] + payload[3] > 0) {
    Serial.write(payload, 4);
  }
  delay(1);
}
