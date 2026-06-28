#include "mbed.h"

// ---------------- UART ----------------
UnbufferedSerial pc(USBTX, USBRX, 115200);

// ---------------- LCD PINS (4-bit mode) ----------------
// Match your Arduino pins: D2, D3, D4, D8, D10, D11
DigitalOut lcd_rs(PA_10);   // D2
DigitalOut lcd_en(PB_3);    // D3
DigitalOut lcd_d4(PB_5);    // D4
DigitalOut lcd_d5(PA_9);    // D8
DigitalOut lcd_d6(PB_6);    // D10
DigitalOut lcd_d7(PA_7);    // D11

// ---------------- Sensors & Actuators ----------------
DigitalIn vibrationPin(PB_4);   // D5
DigitalOut ledPin(LED1);

DigitalOut trigPin(PA_8);       // D6
DigitalIn echoPin(PA_6);        // D7

PwmOut servo(PA_5);             // D9 (PWM)

// ---------------- LCD FUNCTIONS ----------------
void lcd_pulse() {
    lcd_en = 1;
    wait_us(1);
    lcd_en = 0;
    wait_us(50);
}

void lcd_write4(int value) {
    lcd_d4 = (value >> 0) & 1;
    lcd_d5 = (value >> 1) & 1;
    lcd_d6 = (value >> 2) & 1;
    lcd_d7 = (value >> 3) & 1;
    lcd_pulse();
}

void lcd_cmd(int cmd) {
    lcd_rs = 0;
    lcd_write4(cmd >> 4);
    lcd_write4(cmd & 0x0F);
    wait_us(40);
}

void lcd_data(int data) {
    lcd_rs = 1;
    lcd_write4(data >> 4);
    lcd_write4(data & 0x0F);
    wait_us(40);
}

void lcd_init() {
    wait_us(50000);
    lcd_rs = 0;
    lcd_en = 0;

    lcd_write4(0x03);
    wait_us(4500);
    lcd_write4(0x03);
    wait_us(4500);
    lcd_write4(0x03);
    wait_us(150);
    lcd_write4(0x02);

    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);
    wait_us(2000);
}

void lcd_set(int col, int row) {
    int offsets[] = {0x00, 0x40};
    lcd_cmd(0x80 | (col + offsets[row]));
}

void lcd_print(const char *s) {
    while (*s) lcd_data(*s++);
}

// ---------------- ULTRASONIC ----------------
long getDistance() {
    trigPin = 0;
    wait_us(2);
    trigPin = 1;
    wait_us(10);
    trigPin = 0;

    Timer t;
    while (!echoPin.read());
    t.start();
    while (echoPin.read());
    t.stop();

    long duration = chrono::duration_cast<chrono::microseconds>(t.elapsed_time()).count();
    long distance = duration * 0.034 / 2;

    return distance;
}

// ---------------- MAIN ----------------
int main() {
    lcd_init();
    lcd_set(0, 0);
    lcd_print("Dam Monitoring");
    thread_sleep_for(1500);
    lcd_cmd(0x01);

    // Servo setup
    servo.period_ms(20);  // 50Hz
    servo.write(0.0f);    // 0 degrees

    while (true) {

        // ---------------- EARTHQUAKE STATUS ----------------
        int state = vibrationPin.read();

        lcd_set(0, 0);
        if (state == 0) {
            lcd_print("Earthquake YES ");
            pc.write("Earthquake: DETECTED\n", 24);
            ledPin = 1;
        } else {
            lcd_print("Earthquake NO  ");
            pc.write("Earthquake: NOT DETECTED\n", 28);
            ledPin = 0;
        }

        // ---------------- WATER LEVEL + GATE STATUS ----------------
        long distance = getDistance();
        int threshold = 20;

        lcd_set(0, 1);

        if (distance < threshold) {
            lcd_print("Gate: OPEN     ");
            servo.write(0.5f);   // 90 degrees

            pc.write("Gate: OPEN\n", 11);
            pc.write("Water Level: HIGH\n", 19);
        } 
        else {
            lcd_print("Gate: CLOSE    ");
            servo.write(0.0f);   // 0 degrees

            pc.write("Gate: CLOSE\n", 12);
            pc.write("Water Level: LOW\n", 18);
        }

        pc.write("----------------------\n", 23);
        thread_sleep_for(300);
    }
}
