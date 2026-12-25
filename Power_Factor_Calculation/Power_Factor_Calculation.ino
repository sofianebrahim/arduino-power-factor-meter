//General Variables % Constants
#define VOLTAGE_SENSOR A1
#define CURRENT_SENSOR A0
#define V_REF 4.5
#define ADC_FULL_SCALE 1024.0
#define WINDOWED_SAMPLES 400
#define DELAY_BUF_SIZE 64
bool plotting = true;
unsigned long lastPrinting = 0;
unsigned long sampleCount = 0;

// Phase delay in samples for VI product and plotter alignment.
// + delays voltage relative to current; - delays current relative to voltage.
int phaseDelaySamples = -8;

//Voltage Variables & Constants
#define R_TOP 96.2
#define R_BOTTOM 9.7
const double TRANSFORMER_RATIO = 235.0 / 13.4;
#define VOLTAGE_CALIBRATION_FACTOR 0.918
double instantaneousVoltageSmall = 0.0;
double instantaneousVoltage = 0.0;
double lastMaxVoltage = 0.0;
double maxVoltage = 0.0;
double rmsVoltage = 0.0;
double voltageOffsetADC = 512.0;
double sumSquareVoltage = 0.0;

//Current Variables & Constants
double ampsPerVolt = 1.601110363;
double currentOffsetADC = 512.0;
double instantaneousCurrent = 0.0;
double lastMaxCurrent = 0.0;
double maxCurrent = 0.0;
double rmsCurrent = 0.0;
double sumSquareCurrent = 0.0;

//Power Variables & Constants
double sumProductVI = 0.0;
double realPower = 0.0;
double apparentPower = 0.0;
double powerFactor = 0.0;

//Circular buffers for phase alignment in sumProductVI and plotting
double voltageBuf[DELAY_BUF_SIZE] = {0.0};
double currentBuf[DELAY_BUF_SIZE] = {0.0};
int bufIndex = 0;

void setup() {
  Serial.begin(115200);
  pinMode(VOLTAGE_SENSOR, INPUT);
  pinMode(CURRENT_SENSOR, INPUT);

  long voltageSum = 0;
  long currentSum = 0;
  const int samples = 1000;
  for (int i = 0; i < samples; i++) {
    voltageSum += analogRead(VOLTAGE_SENSOR);
    currentSum += analogRead(CURRENT_SENSOR);
    delayMicroseconds(500);
  }
  voltageOffsetADC = (double)voltageSum / samples;
  currentOffsetADC = (double)currentSum / samples;
}

void loop() {
  //Get Values of ADC and then the base voltages
  double voltageADC = ( analogRead(VOLTAGE_SENSOR) - voltageOffsetADC ) * V_REF / ADC_FULL_SCALE;
  double currentADC = ( analogRead(CURRENT_SENSOR) - currentOffsetADC ) * V_REF / ADC_FULL_SCALE;

  //Voltage Calculations
  instantaneousVoltageSmall = voltageADC * (R_TOP + R_BOTTOM) / R_BOTTOM;
  instantaneousVoltage = instantaneousVoltageSmall * TRANSFORMER_RATIO * VOLTAGE_CALIBRATION_FACTOR;
  //Current Calculations
  instantaneousCurrent = currentADC * ampsPerVolt;

  if(fabsf(instantaneousVoltage) > lastMaxVoltage){
    lastMaxVoltage = fabsf(instantaneousVoltage);
  }
  if(fabsf(instantaneousCurrent) > lastMaxCurrent){
    lastMaxCurrent = fabsf(instantaneousCurrent);
  }

  // Store samples in circular buffer
  voltageBuf[bufIndex] = instantaneousVoltage;
  currentBuf[bufIndex] = instantaneousCurrent;

  double vAligned = instantaneousVoltage;
  double iAligned = instantaneousCurrent;

  if (phaseDelaySamples > 0) {
    int delay = phaseDelaySamples;
    if (delay >= DELAY_BUF_SIZE) {
      delay = DELAY_BUF_SIZE - 1;
    }
    int delayedIdx = (bufIndex - delay + DELAY_BUF_SIZE) % DELAY_BUF_SIZE;
    vAligned = voltageBuf[delayedIdx];
  } else if (phaseDelaySamples < 0) {
    int delay = -phaseDelaySamples;
    if (delay >= DELAY_BUF_SIZE) {
      delay = DELAY_BUF_SIZE - 1;
    }
    int delayedIdx = (bufIndex - delay + DELAY_BUF_SIZE) % DELAY_BUF_SIZE;
    iAligned = currentBuf[delayedIdx];
  }

  bufIndex++;
  if (bufIndex >= DELAY_BUF_SIZE) {
    bufIndex = 0;
  }

  sumSquareVoltage += (double)instantaneousVoltage * (double)instantaneousVoltage;
  sumSquareCurrent += (double)instantaneousCurrent * (double)instantaneousCurrent;
  sumProductVI += (double)vAligned * (double)iAligned;
  sampleCount++;

  if(sampleCount >= WINDOWED_SAMPLES){
    rmsVoltage = sqrt(sumSquareVoltage / sampleCount);
    rmsCurrent = sqrt(sumSquareCurrent / sampleCount);

    if(rmsVoltage <= 3.0){
      rmsVoltage = 0.0;
      maxVoltage = 0.0;
    }
    else{
      maxVoltage = lastMaxVoltage;
    }

    if(rmsCurrent <= 0.06){
      rmsCurrent = 0.0;
      maxCurrent = 0.0;
      realPower = 0.0;
      apparentPower = 0.0;
      powerFactor = 0.0;
    }
    else{
      realPower = sumProductVI / sampleCount;
      apparentPower = rmsVoltage * rmsCurrent;
      powerFactor = realPower / apparentPower;
      maxCurrent = lastMaxCurrent;
    }

    if(powerFactor > 1.0){
      powerFactor = 1.0;
    }
    if(powerFactor < -1.0){
      powerFactor = -1.0;
    }

    lastMaxVoltage = 0.0;
    lastMaxCurrent = 0.0;
    sumSquareVoltage = 0.0;
    sumSquareCurrent = 0.0;
    sumProductVI = 0.0;
    sampleCount = 0;
  }

  //Plotting Waves (aligned with the phaseDelaySamples shift)
  if(plotting){
    Serial.print("Voltage:");
    Serial.print(vAligned);
    Serial.print(",Current(mA):");
    Serial.println(iAligned * 1000);
  } 
  //Printing Output
  if(!plotting && (millis() - lastPrinting) >= 500){
    lastPrinting = millis();
    Serial.print("Max Voltage:");
    Serial.print(maxVoltage);
    Serial.print("V, ");
    Serial.print("RMS Voltage:");
    Serial.print(rmsVoltage);
    Serial.println("V.");
    Serial.print("Max Current:");
    Serial.print(maxCurrent * 1000);
    Serial.print("mA, ");
    Serial.print("RMS Current:");
    Serial.print(rmsCurrent * 1000);
    Serial.println("mA.");
    Serial.print("Real Power:");
    Serial.print(realPower);
    Serial.print("W, ");
    Serial.print("Apparent Power:");
    Serial.print(apparentPower);
    Serial.print("VA, ");
    Serial.print("Power Factor:");
    Serial.println(powerFactor, 3);
  }
}
