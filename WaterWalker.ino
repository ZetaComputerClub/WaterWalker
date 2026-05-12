#include <cstdint>
#include <cstdlib>
#include <vector>
#include <iostream>
#include <IRremote.hpp>
#include <Arduino.h>

typedef uint8_t PINTYPE;
#define ONE 12
#define TWO 24
#define THREE 94

#define AVANZ ONE
#define RIGHT TWO
#define LEFT THREE

#define DELAY_SPEED 1000

#define PIN_RED_1 A3
#define PIN_RED_2 A2

#define SOUND_PIN A1

#define PIN_WATER_SENSOR A5
#define WATER_LED A0

#define WATER_DANGEROUS_PERCENTAGE 68

const PINTYPE IR_SENSOR_RECV_PIN = 12;

typedef enum Status {
	ONLINE, OFFLINE
};

typedef enum Pin_Status {
	OKAY, SETTING_NEEDED
};

typedef struct Propeller {
	PINTYPE pin_inb;
	PINTYPE pin_ina;
	Status status;
	Pin_Status pin_status;
	const char* name;
	
	void setUp(Status _Status) {
		if (_Status == ONLINE) {
			if (pin_status == OKAY) {
				digitalWrite(pin_inb, HIGH);
				digitalWrite(pin_ina, LOW);
				status = ONLINE;
			}
			if (pin_status == SETTING_NEEDED) {
				pinMode(pin_inb, OUTPUT);
				pinMode(pin_ina, OUTPUT);
				
				digitalWrite(pin_inb, HIGH);
				digitalWrite(pin_ina, LOW);
				pin_status = OKAY;
				status = ONLINE;
			}
		}
		if (_Status == OFFLINE) {
			if (pin_status == OKAY) {
				digitalWrite(pin_inb, HIGH);
				digitalWrite(pin_ina, HIGH);
				status = OFFLINE;
			}
			if (pin_status == SETTING_NEEDED) {
				pinMode(pin_inb, OUTPUT);
				pinMode(pin_ina, OUTPUT);
				
				digitalWrite(pin_inb, HIGH);
				digitalWrite(pin_ina, HIGH);
				pin_status = OKAY;
				status = OFFLINE;
			}
		}
	}		
} __attribute__((packed));

typedef struct DistanceSensor {
	PINTYPE trig;
	PINTYPE echo;
	
	Pin_Status pin_status;
	
	float getDistanceInCm(void) {
		if (pin_status == SETTING_NEEDED) {
			pinMode(trig, OUTPUT);
			pinMode(echo, INPUT);
		}
		digitalWrite(trig, LOW);
		delayMicroseconds(2);
		
		digitalWrite(trig, HIGH);
		delayMicroseconds(10);
		digitalWrite(trig, LOW);
		
		long duration = pulseIn(echo, HIGH);
		
		float distance = duration * 0.017f;
		Serial.println(distance);
		return distance;
	}
} __attribute__((packed));

std::vector<Propeller> PROPELLERS_GROUP = {
	{4, 5, OFFLINE, SETTING_NEEDED, "prop_right"}, // 0
	{9, 8, OFFLINE, SETTING_NEEDED, "prop_left"}, // 1
	{7, 6, OFFLINE, SETTING_NEEDED, "prop_avanz_right"}, // 2
	{3, 2, OFFLINE, SETTING_NEEDED, "prop_avanz_left"}, // 3
};

DistanceSensor dsensor = {10, 11, SETTING_NEEDED};

Propeller& prop_right = PROPELLERS_GROUP[0];
Propeller& prop_left = PROPELLERS_GROUP[1];
Propeller& prop_avanz_right = PROPELLERS_GROUP[2];
Propeller& prop_avanz_left = PROPELLERS_GROUP[3];

void PinPropellerSetup(void) {
	for (size_t i = 0; i < PROPELLERS_GROUP.size(); i++) {
		pinMode(PROPELLERS_GROUP[i].pin_inb, OUTPUT);
		pinMode(PROPELLERS_GROUP[i].pin_ina, OUTPUT);
		PROPELLERS_GROUP[i].pin_status = OKAY;
	}
}

void DistanceSensorSetup(void) {
	pinMode(dsensor.trig, OUTPUT);
	pinMode(dsensor.echo, INPUT);
	dsensor.pin_status = OKAY;
}

void initIRModule(void) {
	IrReceiver.begin(IR_SENSOR_RECV_PIN, ENABLE_LED_FEEDBACK);
	return;
}

void setup() {
	Serial.begin(9600);
	PinPropellerSetup();
	DistanceSensorSetup();
	initIRModule();
	pinMode(PIN_RED_1, OUTPUT);
	pinMode(PIN_RED_2, OUTPUT);
	pinMode(PIN_WATER_SENSOR, INPUT);
	pinMode(WATER_LED, OUTPUT);
	pinMode(SOUND_PIN, OUTPUT);
}

inline void avanz(void) {
	prop_avanz_right.setUp(ONLINE); 
	prop_avanz_left.setUp(ONLINE);
		
	delay(DELAY_SPEED);
		
	prop_avanz_right.setUp(OFFLINE);
	prop_avanz_left.setUp(OFFLINE);
	return;
}

inline void right(void) {
	// PROPELLERS_GROUP[0].setUp(ONLINE);
	// PROPELLERS_GROUP[1].setUp(ONLINE);
	prop_left.setUp(ONLINE);
	
	delay(DELAY_SPEED);
	
	// PROPELLERS_GROUP[0].setUp(OFFLINE);
	// PROPELLERS_GROUP[1].setUp(OFFLINE);
	prop_left.setUp(OFFLINE);
	return;
}

inline void left(void) {
	// PROPELLERS_GROUP[0].setUp(ONLINE);
	// PROPELLERS_GROUP[1].setUp(ONLINE);
	prop_right.setUp(ONLINE);
	
	delay(DELAY_SPEED);
	
	// PROPELLERS_GROUP[0].setUp(OFFLINE);
	// PROPELLERS_GROUP[1].setUp(OFFLINE);
	prop_right.setUp(OFFLINE);
	return;
}

void stop(void) {
	for (size_t i = 0; i < PROPELLERS_GROUP.size(); i++) {
		PROPELLERS_GROUP[i].setUp(OFFLINE);
	}
}

void read_water_sensor(void) {
	short int value = analogRead(PIN_WATER_SENSOR);
	int percentage = map(value, 0, 1023, 0, 100);
	if (percentage >= WATER_DANGEROUS_PERCENTAGE) {
		digitalWrite(WATER_LED, HIGH);
		return;
	}
	digitalWrite(WATER_LED, LOW);
}




void loop() {

	static unsigned long lastMeasure = 0;
	unsigned long now = millis();

	// read_water_sensor();
	bool too_near = false;
	
	/*
	if (now - lastMeasure >= 100) {
		lastMeasure = now;
		if (dsensor.getDistanceInCm() <= 10.00) {
			too_near = true;
			digitalWrite(PIN_RED_1, HIGH);
			digitalWrite(PIN_RED_2, HIGH);
			digitalWrite(SOUND_PIN, HIGH);

		} else {
			digitalWrite(PIN_RED_1, LOW);
			digitalWrite(PIN_RED_2, LOW);
			digitalWrite(SOUND_PIN, LOW);
		}
	}
	*/

	if (IrReceiver.decode()) {
		Serial.println(IrReceiver.decodedIRData.command);
		// return;
		if (IrReceiver.decodedIRData.command == AVANZ) {
			if (too_near) {
				stop();
			} else {
				avanz();
			}
		}
		if (IrReceiver.decodedIRData.command == RIGHT) {
			right();
		}
		if (IrReceiver.decodedIRData.command == LEFT) {
			left();
		}

		IrReceiver.resume();
	}
	
}
		





	
			
				
			
	
