#include "health_check.h"
#include "config.h"
#include "model.h"
#include "firebase_handler.h"

double mean[] = {56.83602081, 57.71040312, 29.87807542};
double sigma[] = {15.26782282, 15.34766142,  0.17856439};

void handleHealthCheck(){
    double input[7] = {0, 0, 0, 0, 0, 0, 0};
    input [0] = (bmpData.temperature * 1.8 + 32 - mean[0]) / sigma[0];
    input [1] = (dhtData.humidity - mean[1]) / sigma[1];
    input [2] = (bmpData.pressure / 33.8639 - mean[2]) / sigma[2];
    input [systemState.season + 2] = 1;
    double result = score(input);
    double p = 1.0 / (1.0 + exp(-result));

    Serial.println("===== Health Check =====");
    Serial.printf("Temperature (F): %.2f, Humidity: %.2f, Pressure (inHg): %.2f\n",
            bmpData.temperature * 1.8 + 32,
            dhtData.humidity,
            bmpData.pressure / 33.8639);
    Serial.printf("Normalized inputs: %.2f, %.2f, %.2f, season=%d\n",
            input[0], input[1], input[2], systemState.season);
    Serial.printf("Score: %.4f, Probability: %.4f\n", result, p);

    if (p < 0.55){
        uploadHealth(false);
        Serial.println("Health Status: UNHEALTHY");
    }else{
        uploadHealth(true);
        Serial.println("Health Status: HEALTHY");
    }
}

