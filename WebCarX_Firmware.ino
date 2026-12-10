void setup() {
  

}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    char reply[64];
    size_t n = Protocol::handle(line.c_str(), line.length(), reply, sizeof reply);
    if (n) Serial.println(reply);
    Control::onAnyMessage();
  }
}
