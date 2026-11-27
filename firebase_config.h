#ifndef FIREBASE_CONFIG_H
#define FIREBASE_CONFIG_H

#include <Arduino.h>
#include <Firebase_ESP_Client.h>

#include "addons/TokenHelper.h"
#include "addons/TokenHelper.h"

// Credenciais exatas do seu Firebase
#define API_KEY "AIzaSyAXlocVwtSeoiAl0VRE0mrDL-eHY4js_ZE" 
#define DATABASE_URL "https://carrop-default-rtdb.firebaseio.com"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

void initFirebase() {
    Serial.println("A ligar ao Firebase...");
    
    config.api_key = API_KEY;
    config.database_url = DATABASE_URL;
    
    // Como o seu banco está com leitura/escrita = true, usamos o modo de teste (ignora login)
    config.signer.test_mode = true;
    
    config.token_status_callback = tokenStatusCallback;
    
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    
    Serial.println("Firebase inicializado em Modo Teste!");
}

void enviarDadosFirebase(float velocidade, String status) {
    // Só envia se o Firebase estiver pronto para comunicação
    if (Firebase.ready()) {
        if (Firebase.RTDB.setFloat(&fbdo, "radar/ultima_velocidade", velocidade)) {
            Serial.println("Velocidade enviada ao Firebase!");
        } else {
            Serial.println("Erro ao enviar: " + fbdo.errorReason());
        }

        Firebase.RTDB.setString(&fbdo, "radar/ultimo_status", status);
    }
}

#endif