/* Blynk */
#define BLYNK_TEMPLATE_ID "TMPL3TIQnr9SG"
#define BLYNK_TEMPLATE_NAME "NEW KNEE"
#define BLYNK_AUTH_TOKEN "WojPuz1S9-2a04atGbdA8gQJaHxA6vDm"

/* WiFi */
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

/* Sensors */
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>


/* TensorFlow Lite */
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/system_setup.h"

#include "model.h"

/* WiFi credentials */
char ssid[] = "iotdata";
char pass[] = "12345678";

/* Sensor Pins */
#define FLEX 34
#define FORCE 35
#define BUZ 15 //buzzer

/* MPU6050 */
Adafruit_MPU6050 mpu;

/* TensorFlow namespace */
namespace {

tflite::MicroErrorReporter error_reporter;
tflite::AllOpsResolver resolver;

const tflite::Model* model;
tflite::MicroInterpreter* interpreter;

/* Tensor arena */
constexpr int tensorArenaSize = 15 * 1024;
uint8_t tensorArena[tensorArenaSize];

}

/* Tensor pointers */
TfLiteTensor* input;
TfLiteTensor* output;

/* Blynk timer */
BlynkTimer timer;


/* Function to send data */

void sendData()
{

sensors_event_t a,g,temp;
mpu.getEvent(&a,&g,&temp);

float ax = a.acceleration.x;
float ay = a.acceleration.y;
float az = a.acceleration.z;

int flexRaw = analogRead(FLEX);
int forceRaw = analogRead(FORCE);

/* TinyML input */

input->data.f[0] = ay;
input->data.f[1] = flexRaw;
input->data.f[2] = forceRaw;

/* Run AI */

interpreter->Invoke();

float prediction = output->data.f[0];
Serial.println(prediction);
/* Status */

String status;

if(prediction > 0.42){
digitalWrite(BUZ,HIGH);//buzzer
status = "UNSAFE";
}
else{
digitalWrite(BUZ,LOW);//buzzer
status = "SAFE";
}

/* Send to Blynk */

Blynk.virtualWrite(V0, ax);
Blynk.virtualWrite(V1, ay);
Blynk.virtualWrite(V2, az);
Blynk.virtualWrite(V3, flexRaw);
Blynk.virtualWrite(V4, forceRaw);
Blynk.virtualWrite(V5, status);

/* Serial monitor */

Serial.println("-----Sensor Data-----");

Serial.print("AX: ");
Serial.println(ax);

Serial.print("AY: ");
Serial.println(ay);

Serial.print("AZ: ");
Serial.println(az);

Serial.print("Flex: ");
Serial.println(flexRaw);

Serial.print("Force: ");
Serial.println(forceRaw);

Serial.print("Prediction: ");
Serial.println(status);

Serial.println("---------------------");

}

void setup()
{

Serial.begin(115200);

pinMode(FLEX, INPUT);
pinMode(FORCE, INPUT);
pinMode(BUZ,OUTPUT);//buzzer

/* Blynk connect */

Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

/* MPU6050 */

if(!mpu.begin())
{
Serial.println("MPU6050 not found");
while(1);
}

Serial.println("MPU6050 Ready");

/* TensorFlow setup */

tflite::InitializeTarget();

model = tflite::GetModel(knee_model);

if(model->version()!=TFLITE_SCHEMA_VERSION)
{
Serial.println("Model schema mismatch");
while(1);
}

interpreter = new tflite::MicroInterpreter(
model,
resolver,
tensorArena,
tensorArenaSize,
&error_reporter
);

if(interpreter->AllocateTensors()!=kTfLiteOk)
{
Serial.println("Tensor allocation failed");
while(1);
}

input = interpreter->input(0);
output = interpreter->output(0);

Serial.println("TinyML Model Ready");

/* Timer */

timer.setInterval(2000L, sendData);

}

void loop()
{

Blynk.run();
timer.run();

}
