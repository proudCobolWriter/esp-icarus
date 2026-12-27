// fuck you imperial unit system

#include "HX711.h" // pick the HX711 library by Rob Tillaart
#include <LCD_I2C.h> // pick the one by Blackhack
#include <Preferences.h> // native ESP32 lib

#define LOADCELL_DT_PIN 18
#define LOADCELL_SCK_PIN 19

#define TARE_BUTTON_PIN 23

#define I2C_LCD1602_ADDR 0x27

HX711 scale;
LCD_I2C lcd(I2C_LCD1602_ADDR, 16, 2);
Preferences prefs;

constexpr unsigned long TARE_BUTTON_CONFIRM_EXPIRE = 5000UL;									// in ms
constexpr unsigned long TARE_BUTTON_COOLDOWN = 500UL;											// in ms
constexpr const char *WELCOME_TEXT = "Hello!   Bonjour!   Hola!   Guten Tag!   Buongiorno!   "; // this text will continuously scroll to the right upon startup
constexpr uint8_t SAMPLE_SIZE = 10;
constexpr float DEFAULT_CAL_MASS = 3.92f;

unsigned long tare_button_lastpress = 0UL; // in ms as well
bool tare_button_awaits_release = false;
bool tare_confirm = false;

volatile float calibration_factor = 1.0f;
volatile float pending_cal_mass = 0.0f;
volatile float latest_reading = 0.0f;
volatile float latest_tare = 0.0f;

volatile bool new_reading_ready = false;
volatile bool trigger_tare = false;
volatile bool tare_done = false;
volatile bool trigger_recalibrate = false;
volatile bool recalibrate_done = false;
volatile bool reset_calibration = false;

struct ParsedUserInput_st {
	float number;
	bool invalid;
};

/* REFERENCES FOR CALIBRATION

2 cent euro coin : 3.06g
5 cent euro coin : 3.92g
Sheet of A4 paper : 5g
Water : obviously has a density of 1

*/

// User input ring buffer

constexpr uint8_t buffer_size = 32; // the maximum amount of characters that can be understood
uint8_t head = 0;					// write index

char buffer[buffer_size] = {};

void push(char *b, char value, uint8_t &h, const uint8_t size) {
	const uint8_t new_index = (h + 1) % size;

	b[h] = value;
	h = new_index;
}

bool contains(const char *b, const char *word, uint8_t h, const uint8_t size) {
	const size_t word_length = strlen(word);

	if (word_length == 0 || word_length > size) {
		return false;
	}

	for (size_t i = 0; i < word_length; i++) {
		h = (h + size - 1) % size;

		if (b[h] != word[word_length - 1 - i]) {
			return false;
		}
	}

	return true;
}

uint8_t length(const char *b, uint8_t h, const uint8_t size) { // returns the amount of non zero bytes before head
	uint8_t len = 0;

	for (uint8_t i = 0; i < size; i++) {
		h = (h + size - 1) % size;

		if (b[h] == 0) {
			break;
		} else {
			len++;
		}
	}

	return len;
}

bool command(const char *b, const char *word, uint8_t h, const uint8_t size) {
	const size_t word_length = strlen(word);
	if (word_length == 0)
		return false;

	const uint8_t actual_len = length(b, h, size);

	const bool is_full_name = (actual_len == word_length) && contains(b, word, h, size);

	char alias[2] = {word[0], '\0'};
	const bool is_alias = (actual_len == 1) && contains(b, alias, h, size);

	return is_full_name || is_alias;
}

String read(const char *b, uint8_t depth, uint8_t h, const uint8_t size) {
	if (depth == 0 || size == 0) {
		return String("");
	}

	if (depth > size) {
		depth = size;
	}

	char str[depth + 1];
	str[depth] = '\0';

	uint8_t pos = (h + size - 1) % size;

	for (uint8_t i = 0; i < depth; i++) {
		str[depth - 1 - i] = b[pos];
		pos = (pos + size - 1) % size;
	}

	return String(str);
}

void clear(char *b, uint8_t &h, const uint8_t size) {
	memset(b, 0, size);
	h = 0;
}

// Runtime

bool is_newline(const char chr) { return chr == '\n' || chr == '\r'; }

void setup_screen() {
	lcd.setCursor(0, 0);
	lcd.print(F("Mass:   Press to"));
	lcd.setCursor(0, 1);
	lcd.print(F(" 0.00g    TARE  "));
}

void update_screen(const float reading) {
	constexpr uint8_t allowed_window_size = 8;

	const bool in_grams = fabsf(reading) < 1000;
	const float mass = in_grams ? reading : reading / 1000;

	char buf[allowed_window_size + 1];
	char mag[allowed_window_size];

	snprintf(mag, sizeof(mag), in_grams ? "%.2fg" : "%.2fkg", fabsf(mass));
	buf[0] = (reading < 0.0f) ? '-' : ' ';

	size_t n = strlen(mag);
	if (n > allowed_window_size - 1)
		n = allowed_window_size - 1;

	memcpy(&buf[1], mag, n);
	memset(&buf[1 + n], ' ', (allowed_window_size - 1) - n);
	buf[allowed_window_size] = '\0';

	lcd.setCursor(0, 1);
	lcd.print(buf);
}

void setup() {
	Serial.begin(115200);
	delay(500);

	prefs.begin("config", false); // false -> read and write
	calibration_factor = prefs.getFloat("calib_factor", 1.0f);
	prefs.end();

	pinMode(TARE_BUTTON_PIN, INPUT);

	Serial.println(F("Initializing LCD1602 display..."));

	lcd.begin();
	lcd.noBacklight();

	delay(500);
	
	lcd.backlight();
	lcd.print(F("LCD init... v1.0"));
	lcd.setCursor(0, 1);

	constexpr float load_animation_duration_sec = 2.0f;
	constexpr float text_scroll_duration_sec = 5.0f;

	for (uint8_t i = 0; i < 16; i++) {
		lcd.write(0xFF);
		delay(load_animation_duration_sec / 16 * 1000UL);
	}

	lcd.noBacklight();
	lcd.clear();

	delay(500);

	lcd.backlight();
	lcd.noAutoscroll();
	lcd.setCursor(0, 0);

	delay(500);

	const unsigned long start_time = millis();
	const uint8_t text_length = strlen(WELCOME_TEXT);

	uint16_t i = 0;
	while (millis() - start_time < text_scroll_duration_sec * 1000UL) {
		lcd.clear();

		char str[17];
		str[16] = '\0';

		for (uint8_t j = 0; j < 16; j++) {
			str[j] = WELCOME_TEXT[(j + i) % text_length];
		}

		lcd.print(str);
		i += 1;

		delay(500);
	}

	delay(500);

	lcd.clear();

	Serial.println(F("Initializing HX711..."));

	scale.begin(LOADCELL_DT_PIN, LOADCELL_SCK_PIN);
	scale.set_scale(calibration_factor); // loads the NVS calibration_factor there
	scale.tare(SAMPLE_SIZE);			 // gets rid of the enormous offset at first

	Serial.print(F("Tare: "));
	Serial.println(scale.get_tare());

	Serial.println(F("Began loadcell!"));
	Serial.println(F("Use the following commands: \"tare\",\"calibrate\""));
	Serial.println(F("or its shorthands known as: \"t\",\"c\""));
	Serial.println();
	Serial.println(F("! IMPORTANT NOTICE:"));
	Serial.println(F("* You must use a line ending for the commands to work!"));
	Serial.println();

	setup_screen();

	xTaskCreatePinnedToCore(scaleTask, "ScaleTask", 4096, NULL, 1, NULL, 0);
}

void scaleTask(void *parameter) {
	for (;;) {
		if (trigger_tare) {
			scale.tare(SAMPLE_SIZE);
			latest_tare = scale.get_tare();

			new_reading_ready = false;
			latest_reading = 0.0f;
			trigger_tare = false;
			tare_done = true;
		}

		if (trigger_recalibrate) {
			if (reset_calibration) {
				calibration_factor = 1.0f;
			} else {
				const float raw_delta = scale.get_value(SAMPLE_SIZE);
				calibration_factor = raw_delta / pending_cal_mass;
			};

			scale.set_scale(calibration_factor);

			prefs.begin("config", false); // false -> read and write
			prefs.putFloat("calib_factor", calibration_factor);
			prefs.end();

			reset_calibration = false;
			trigger_recalibrate = false;
			recalibrate_done = true;
		}

		if (scale.is_ready()) {
			latest_reading = scale.get_units(SAMPLE_SIZE); // averages a sample of SAMPLE_SIZE readings
			new_reading_ready = true;
		}

		vTaskDelay(pdMS_TO_TICKS(10));
	}
}

void loop() {
	const unsigned long now = millis();

	const bool button_pressed = digitalRead(TARE_BUTTON_PIN);
	const bool under_cooldown = now - tare_button_lastpress < TARE_BUTTON_COOLDOWN;

	if (button_pressed && !under_cooldown && !tare_button_awaits_release) {
		Serial.println(F("Button pressed!"));

		if (tare_confirm) {
			trigger_tare = true;
			setup_screen();
		} else {
			lcd.setCursor(0, 0);
			lcd.print(F("Press again to  "));
			lcd.setCursor(0, 1);
			lcd.print(F("confirm the TARE"));
		}

		tare_confirm = !tare_confirm;
		tare_button_awaits_release = true;
		tare_button_lastpress = now; // standard cooldown system
	} else if (!button_pressed && tare_button_awaits_release) {
		Serial.println(F("Button released!"));

		tare_button_awaits_release = false;
		tare_button_lastpress = now; // prevents floating GPIO inputs from retriggering a button press immediately after letting go of the button
	}

	if (tare_confirm) {
		if (now - tare_button_lastpress > TARE_BUTTON_CONFIRM_EXPIRE) {
			tare_confirm = false;
			setup_screen();
		}

		return;
	}

	if (new_reading_ready && !trigger_tare && !trigger_recalibrate) {
		new_reading_ready = false;

		Serial.print(F("Reading: "));
		Serial.print(latest_reading, 2);
		Serial.print(F("g | calibration_factor: "));
		Serial.println(calibration_factor, 2);

		update_screen(latest_reading);
	}

	if (tare_done) {
		tare_done = false;
		Serial.printf("Tare completed! The new tare is: %.2f\n", latest_tare);
	}

	if (recalibrate_done) {
		recalibrate_done = false;
		Serial.printf("Recalibrated! The new factor (or divider actually) has been saved (%.2f)\n", calibration_factor);
	}

	static bool has_pending_cmd = false;

	while (Serial.available()) {
		char input = Serial.read();

		if (is_newline(input)) {
			if (!has_pending_cmd)
				continue;
			has_pending_cmd = false;

			if (command(buffer, "reset", head, buffer_size)) {
				reset_calibration = true;
				trigger_recalibrate = true;
			} else if (command(buffer, "tare", head, buffer_size)) {
				trigger_tare = true;
			} else if (command(buffer, "calibrate", head, buffer_size)) {
				Serial.println(F("Type out the mass in grams you put on the weighing scale..."));
				Serial.println(F("(you can use the command \"default\" or \"d\" if you have a 5 cent euro coin)"));

				clear(buffer, head, buffer_size); // this fix makes sure the "default" or "d" command is registered. (command's tail automatically follows a null value)
				if (!prompt_user(10)) {
					clear(buffer, head, buffer_size);
					return;
				}

				float mass = 0.0f;

				if (command(buffer, "default", head, buffer_size)) {
					mass = DEFAULT_CAL_MASS;
				} else {
					struct ParsedUserInput_st data = process_user_input(8);

					if (data.invalid) {
						Serial.printf("The given number is invalid : %.2f, aborting...\n", data.number);
						clear(buffer, head, buffer_size);
						return;
					}

					mass = data.number;
				}

				Serial.printf("Mass: %.2fg\n", mass);

				pending_cal_mass = mass;
				trigger_recalibrate = true;
			}

			clear(buffer, head, buffer_size); // makes sure the ring buffer is clear to avoid cases where, for example, 'reset' is understood as tare because the last letter is 't'
		} else {
			push(buffer, input, head, buffer_size);
			has_pending_cmd = true;
		}
	}
}

bool prompt_user(uint8_t expire_delay_sec) {
	char input = '\0';

	const unsigned long start_time = millis();
	const unsigned long timeout_ms = expire_delay_sec * 1000UL;

	bool read_nonle_char = false; // no static here, or else it won't reset to false

	while (!read_nonle_char || !is_newline(input)) {
		delay(10);

		if (millis() - start_time > timeout_ms) {
			Serial.println(F("Prompt expired... please rerun the command."));
			return false;
		}

		if (!Serial.available())
			continue;

		input = Serial.read();
		if (!is_newline(input)) {
			read_nonle_char = true;
			push(buffer, input, head, buffer_size);
		}
	}

	return true;
}

struct ParsedUserInput_st process_user_input(uint8_t history) {
	const uint8_t actual_len = length(buffer, head, buffer_size);
	const uint8_t depth = (actual_len < history) ? actual_len : history;
	auto raw_number = read(buffer, depth, head, buffer_size);

	bool invalid_number = false;
	bool separated = false;
	String number = "";

	for (uint8_t i = raw_number.length(); i > 0; i--) {
		char c = raw_number[i - 1];

		if (isdigit(c)) {
			number += c;
		} else if (c == '.' || c == ',') {
			if (separated) {
				invalid_number = true;
				break;
			}

			number += '.';
			separated = true;
		} else {
			break;
		}
	}

	String reversed = "";
	for (uint8_t i = number.length(); i > 0; i--) {
		reversed += number[i - 1];
	}

	auto parsed_number = reversed.toFloat();
	if (parsed_number <= 0.0f) {
		invalid_number = true; // avoids zero division (NaN) and negative mass, also handles the case when the input is an empty string, which turns into 0.0f after .toFloat()
	}

	struct ParsedUserInput_st data = {parsed_number, invalid_number};

	return data;
}