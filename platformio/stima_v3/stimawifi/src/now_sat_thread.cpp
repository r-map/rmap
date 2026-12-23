#include "common.h"

//***********************************************************************************************
//                         global definition to use in NOW callback
// pointers setted by class istance
now_sat_data_t* nowSatThread::global_data=NULL;
static bool have_to_write_config=false;
//***********************************************************************************************

/*
// Define global key PMK ( 16 byte long)
// Have to be the same on all devices wants inter communicate.
const uint8_t mia_pmk[16] = {
    0xA1, 0xB2, 0xC3, 0xD4, 0xE5, 0xF6, 0x07, 0x08,
    0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x11
};

// Define local key LMK ( 16 byte long)
// you can choose any value.Two communicate device have to have the same key.
const uint8_t mio_lmk[16] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
    0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10
};
*/
// do not init memory saved on RTC
//#define RTC_DATA_ATTR RTC_NOINIT_ATTR
static const uint8_t broadcastAddress[] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
static RTC_DATA_ATTR int bootCount;
static RTC_DATA_ATTR volatile uint8_t error_count;
static RTC_DATA_ATTR volatile unsigned int last_state_update;
static RTC_DATA_ATTR volatile state_sat_t state;
static RTC_DATA_ATTR volatile uint16_t seq;
// Flag per verificare se l'invio è completato
static RTC_DATA_ATTR volatile bool transmissionCompleted ;
// Flag per sapere se il canale è cambiato rispetto alla conf salvata
static volatile bool channelchanged;
static now_config_t config;
static RTC_DATA_ATTR volatile uint8_t channel;

// read configuration from EEPROM
static bool read_local_config() {

  if (LittleFS.exists("/satellite.json")) {
    //file exists, read and load
    nowSatThread::global_data->logger->notice(F("nowsat reading satellite config file"));
    File configFile = LittleFS.open("/satellite.json", "r");
    if (configFile) {
      nowSatThread::global_data->logger->notice(F("nowsat opened satellite config file"));
      
      //size_t size = configFile.size();
      // Allocate a buffer to store contents of the file.
      //std::unique_ptr<char[]> buf(new char[size]);
      //configfile.readBytes(buf.get(), size);
      String content = configFile.readString();
      configFile.close();
      
      DynamicJsonDocument doc(256);
      DeserializationError error = deserializeJson(doc,content);
      if (!error){
	const char* ver = doc["ver"]; // "1.0"
	config.paired = doc["paired"];
	JsonArray mac = doc["mastermac"];
	config.peerMac[0]= mac[0]; // 1
	config.peerMac[1]= mac[1]; // 2
	config.peerMac[2]= mac[2]; // 3
	config.peerMac[3]= mac[3]; // 4
	config.peerMac[4]= mac[4]; // 5
	config.peerMac[5]= mac[5]; // 6
	config.channel = doc["channel"];

	nowSatThread::global_data->logger->notice(F("nowsat Config read:"));
	nowSatThread::global_data->logger->notice(F("nowsat paired: %T"),config.paired);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 0: %X"),config.peerMac[0]);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 1: %X"),config.peerMac[1]);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 2: %X"),config.peerMac[2]);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 3: %X"),config.peerMac[3]);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 4: %X"),config.peerMac[4]);
	nowSatThread::global_data->logger->notice(F("nowsat MAC 5: %X"),config.peerMac[5]);
	nowSatThread::global_data->logger->notice(F("nowsat channel: %d"),config.channel);
	nowSatThread::global_data->logger->notice(F("nowsat END config"));
	
	return true;
      } else {
	nowSatThread::global_data->logger->error(F("nowsat reading satellite file: %s"),error.c_str());	
      }
    } else {
      nowSatThread::global_data->logger->warning(F("nowsat satellite file do not exist"));
    }
  }
  return false;
}

// write configuration to EEPROM
  static bool write_local_config() {

  //save the custom parameters to FS
  nowSatThread::global_data->logger->notice(F("nowsat saving satellite config"));
  
  File configFile = LittleFS.open("/satellite.json", "w");
  if (!configFile) {
    nowSatThread::global_data->logger->error(F("nowsat failed to open rmap config file for writing"));
    return false;
  }

  DynamicJsonDocument doc(256); 
  doc[F("ver")] = F(SOFTWARE_VERSION);
  doc[F("paired")] = config.paired;

  //doc[F("mastermac")][0] = config.peerMac[0];
  //doc[F("mastermac")][1] = config.peerMac[1];
  //doc[F("mastermac")][2] = config.peerMac[2];
  //doc[F("mastermac")][3] = config.peerMac[3];
  //doc[F("mastermac")][4] = config.peerMac[4];
  //doc[F("mastermac")][5] = config.peerMac[5];

  JsonArray mastermac = doc[F("mastermac")].to<JsonArray>();
  mastermac.add(config.peerMac[0]);
  mastermac.add(config.peerMac[1]);
  mastermac.add(config.peerMac[2]);
  mastermac.add(config.peerMac[3]);
  mastermac.add(config.peerMac[4]);
  mastermac.add(config.peerMac[5]);
  
  doc[F("channel")] = config.channel;
  char buffer[100];
  serializeJson(doc, buffer, sizeof(buffer));
  configFile.print(buffer);
  configFile.close();
  nowSatThread::global_data->logger->notice(F("nowsat saved satellite config parameter"));
  //end save
  return true;
}

// Callback when data is sent
// this is called by an other thread with other priority level and on CPU 0
// logging do not work: mutex do not work on bi-processor MCU
static void OnDataSent(const  uint8_t *des_addr, esp_now_send_status_t status) {
  //nowSatThread::global_data->logger->notice(F("nowsat OnDataSent"));
  //nowSatThread::global_data->logger->notice(F("nowsat State: %d"),state);
  //nowSatThread::global_data->logger->notice(F("nowsat destination MAC: %X:%X:%X:%X:%X:%X"),
  //		  des_addr[0], des_addr[1], des_addr[2],
  //		  des_addr[3], des_addr[4], des_addr[5]);
  //nowSatThread::global_data->logger->notice("nowsat Last Packet Send Status: %s", status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail"  );
  last_state_update=millis();
  if (status != ESP_NOW_SEND_SUCCESS){
    error_count++;
    state=STATE_SAT_NONE;
    //nowSatThread::global_data->logger->error("nowsat Error sending");
  }else{
    error_count=0;
  }
  //nowSatThread::global_data->logger->notice(F("nowsat State: %d"),state);
}

/*
 Callback when data is received
 this is called by an other thread with other priority level and on CPU 0
 logging do not work: mutex do not work on bi-processor MCU
 a packet is defined by:
 1 byte  type of packet

 Sequence for pairing:
 master    : type 0  : pair request  : struct message_pair_crc
 satellite : type 1  : pair response : struct message_pair_crc
 master    : type 2  : pair ACK      : struct message_pair_crc

 Sequence for data:
 satellite : type 99 : data send     : struct message_data_crc
 master    : type 3  : data ACK      : struct message_pair_crc
 master    : type 10 : data NACK     : struct message_pair_crc      not managed by satellite

 any packey have a squence number incremented by one any transmission
 and a CRC computed for error checking

 The send receive machine have a "state" defined by state_t
 Any change of state have rules for permitted or deny change of state

 Paired state is an addition acondition to take in account for discrimine action to take

 Any message have a datetime time stamp used by satellite to sync system time
 A special packet with sent=1 topic and payload NULL is a packet used to make a sync request
*/
static void OnDataRecv(const esp_now_recv_info_t *esp_now_info, const uint8_t *incomingData, int len) {
  // Create a struct_message to hold incoming sensor readings
  //nowSatThread::global_data->logger->notice(F("nowsat Pacchetto ricevuto da MAC: : %X:%X:%X:%X:%X:%X"),
  //		  esp_now_info->src_addr[0], esp_now_info->src_addr[1], esp_now_info->src_addr[2],
  //		  esp_now_info->src_addr[3], esp_now_info->src_addr[4], esp_now_info->src_addr[5]);
  //nowSatThread::global_data->logger->notice(F("nowsat Bytes received: %d"),len);

 
  int rssi=esp_now_info->rx_ctrl->rssi;
  //frtosLog.notice(F("WiFi signal strength (RSSI): %d dBm"),rssi);

  if (rssi < 0 ) {
    if (nowSatThread::global_data->status->nowsat.rssi != ok && rssi > RSSILIMIT + 5) {
      nowSatThread::global_data->status->nowsat.rssi = ok;
    } else if (nowSatThread::global_data->status->nowsat.rssi != error && rssi < RSSILIMIT -5) {
      nowSatThread::global_data->status->nowsat.rssi = error;
    }
  }
  
  // Controlla se è una richiesta di Pairing
  uint16_t type;
  memcpy(&type, incomingData, sizeof(type));
  if (type == 0) {
    //nowSatThread::global_data->logger->notice("nowsat Richiesta di pairing ricevuta");
    message_pair_crc incomingMessage;
    memcpy(&incomingMessage, incomingData, len);

    uint8_t crc = esp_rom_crc8_le(0, (const uint8_t*)&incomingMessage.message, sizeof(incomingMessage.message));
    //nowSatThread::global_data->logger->notice(F("nowsat computed CRC: %d"),crc);

    if (crc != incomingMessage.crc){
      //nowSatThread::global_data->logger->error("nowsat CRC mismatch");
      //nowSatThread::global_data->logger->error("nowsat crcc=%d  crcr=%d",crc,incomingMessage.crc);
      return;
    }

    if (state != STATE_SAT_NONE){
      //nowSatThread::global_data->logger->error(F("nowsat STATE mismatch: %d, %d"),state, STATE_SAT_NONE);
      state = STATE_SAT_NONE;
      return;
    }

    if (config.paired){
      //nowSatThread::global_data->logger->error("nowsat PAIR mismatch");
      return;
    }
    
    //nowSatThread::global_data->logger->notice(F("nowsat SEQ: %d"),incomingMessage.message.seq);
    seq=incomingMessage.message.seq;
    last_state_update=millis();
    state = STATE_SAT_PAIR_RECEIVED;
    // Answer to tx for pairing confirmation
    // Create a struct message
    message_pair_crc outgoingMessage;
    outgoingMessage.message.type=1;
    outgoingMessage.message.seq=++seq;
    outgoingMessage.message.datetime=now();
    outgoingMessage.crc = esp_rom_crc8_le(0, (const uint8_t*)&outgoingMessage.message, sizeof(outgoingMessage.message));

    add_broadcast_peer();
    esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &outgoingMessage, sizeof(outgoingMessage));
    if (result == ESP_OK) {
      state=STATE_SAT_PAIR_ACK_SENDED;
      //nowSatThread::global_data->logger->notice("nowsat Sent with success");
    } else {
      state=STATE_SAT_NONE;
      //nowSatThread::global_data->logger->error("nowsat Sent with error");
      return;
    }

  } else if (type == 2 ) {
    //nowSatThread::global_data->logger->notice("nowsat ACK al broadcast ricevuta");
    message_pair_crc incomingMessage;
    memcpy(&incomingMessage, incomingData, len);
    uint8_t crc = esp_rom_crc8_le(0, (const uint8_t*)&incomingMessage.message, sizeof(incomingMessage.message));
    if (crc != incomingMessage.crc){
      //nowSatThread::global_data->logger->error("nowsat CRC mismatch");
      return;
    }

    if ((millis() - last_state_update) > TRANSACTION_TIMEOUT){
      //nowSatThread::global_data->logger->error(F("nowsat Transaction timeout %d"),millis() - last_state_update);
      state=STATE_SAT_NONE;
      return;
    }
    
    if (state != STATE_SAT_PAIR_ACK_SENDED){
      //nowSatThread::global_data->logger->error(F("nowsat STATE mismatch: %d, %d"),state, STATE_SAT_PAIR_ACK_SENDED);
      state = STATE_SAT_NONE;
      return;
    }

    if (seq+1 == incomingMessage.message.seq){
      //nowSatThread::global_data->logger->notice(F("nowsat SEQ: %d"),incomingMessage.message.seq);
    }else{
      //nowSatThread::global_data->logger->error(F("nowsat SEQ mismatch: %d, %d"),incomingMessage.message.seq,seq+1);
      return;
    }
    
    if (esp_now_is_peer_exist(esp_now_info->src_addr)){
      //nowSatThread::global_data->logger->notice("nowsat peer già registrato");
    }else{
      // Aggiunge il master come peer specifico
      esp_now_peer_info_t peerInfo = {};
      memcpy(peerInfo.peer_addr, esp_now_info->src_addr, 6);
      peerInfo.channel = 0;
      //peerInfo.ifidx = WIFI_IF_STA;  // Interface used (Station o AP)
      peerInfo.encrypt = false;        // enable with pioarduino only! tasmota configurated with no encryption
      //memcpy(peerInfo.lmk, mio_lmk, 16);
      
      if (esp_now_add_peer(&peerInfo) == ESP_OK) {
	//nowSatThread::global_data->logger->notice("nowsat Master registrato come peer fisso.");      
	//nowSatThread::global_data->logger->notice("nowsat Accoppiamento riuscito!");
	memcpy(config.peerMac, esp_now_info->src_addr, 6); // Salva il MAC reale del master
	config.paired=true;
	error_count=0;
	//Rimuove il peer broadcast generico
	esp_now_del_peer(broadcastAddress);
	have_to_write_config=true;
	setTime(incomingMessage.message.datetime);
	nowSatThread::global_data->esprtc->setTime(now());

      }else{
	//nowSatThread::global_data->logger->notice("nowsat Error adding peer");
      }
    }

    state = STATE_SAT_PAIR_DONE;
    
  } else if (type == 3 ) {
    //nowSatThread::global_data->logger->notice("nowsat ACK ai dati ricevuta");
    message_pair_crc incomingMessage;
    memcpy(&incomingMessage, incomingData, len);
    uint8_t crc = esp_rom_crc8_le(0, (const uint8_t*)&incomingMessage.message, sizeof(incomingMessage.message));
    if (crc != incomingMessage.crc){
      //nowSatThread::global_data->logger->error("nowsat CRC mismatch");
      return;
    }

    if ((millis() - last_state_update) > TRANSACTION_TIMEOUT){
      //nowSatThread::global_data->logger->error(F("nowsat Transaction timeout %d"),millis() - last_state_update);
      state=STATE_SAT_NONE;
      return;
    }
    
    if (state != STATE_SAT_DATA_SENDED){
      //nowSatThread::global_data->logger->error(F("nowsat STATE mismatch: %d, %d"),state, STATE_SAT_DATA_SENDED);
      state = STATE_SAT_NONE;
      return;
    }
    
    if (seq+1 == incomingMessage.message.seq){
      //nowSatThread::global_data->logger->notice(F("nowsat SEQ: %d"),incomingMessage.message.seq);
    }else{
      //nowSatThread::global_data->logger->error(F("nowsat SEQ mismatch: %d, %d"),incomingMessage.message.seq,seq+1);
      return;
    }

    // Sblocca il ciclo principale consentendo il deep sleep
    transmissionCompleted = true;
    if (channelchanged){
      have_to_write_config=true;
    }
    channelchanged=false;
    setTime(incomingMessage.message.datetime);
    nowSatThread::global_data->esprtc->setTime(now());
    state = STATE_SAT_DATA_DONE;
  } else {
    //nowSatThread::global_data->logger->error("nowsat message type unknown");
    return;
  }
}

// add broadcast address to the list of peers
static void add_broadcast_peer(){
  // Register peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  //peerInfo.ifidx = WIFI_IF_STA;  // Interfaccia usata (Station o AP)
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;

  if (esp_now_is_peer_exist(peerInfo.peer_addr)){
    nowSatThread::global_data->logger->notice(F("nowsat now peer broadcast already registered"));
  }else{    
    // Add peer        
    if (esp_now_add_peer(&peerInfo) != ESP_OK){
      nowSatThread::global_data->logger->error(F("nowsat now Failed to add broadcast peer"));
    }
  }
}

// The thread
nowSatThread::nowSatThread(now_sat_data_t* now_sat_data)
  : Thread{"now sat", TASK_NOW_SAT_STACK_SIZE, TASK_NOW_SAT_PRIORITY
           # if portNUM_PROCESSORS > 1
	   ,1  // if multicore 1 indicate the index number of the CPU which the task should be pinned to
           #endif
          },
    data{now_sat_data}
{
  //data->logger->notice("nowsat Create Thread %s %d", GetName().c_str(), data->id);
  data->status->nowsat.memory_collision=ok;
  data->status->nowsat.no_heap_memory=ok;
  data->status->nowsat.rssi=ok;

  global_data=data;
  
  //Start();
  
};

nowSatThread::~nowSatThread()
{
}

void nowSatThread::set_status_summary(void) {

  data->status->summary.err_power_on=false;
  data->status->summary.err_reboot=false;
  data->status->summary.err_georef=false;         // not used
  data->status->summary.err_db=false;
  data->status->summary.err_mqtt_publish=false;   // not used
  data->status->summary.err_mqtt_connect=false;   // not used
  data->status->summary.err_geodef=false;         // not used
  data->status->summary.err_sensor=false;
  data->status->summary.err_novalue=false;
  data->status->summary.err_rtc = false;
  data->status->summary.err_memory = false;
  data->status->summary.err_rssi=false;
  data->status->summary.err_reboot=false;;

  if (bootCount == 0 ){
    esp_reset_reason_t reason=esp_reset_reason();  
    switch (reason) {
      case ESP_RST_POWERON:  data->status->summary.err_power_on=true; break;
      case ESP_RST_SW:  break;       // skip software restart due to this firmware 
      default: data->status->summary.err_reboot=true;
    }
  }
}

void nowSatThread::compute_status_summary(void) {

  // collect error in summary  
  //  data.status.summary.err_power_on= false;	
  //  data.status.summary.err_reboot=	false;
  data->status->summary.err_georef |= 	   ((strcmp(data->station->ident,"") != 0) && (data->status->gps.receive == error && data->status->udp.receive == error));  // not used

  data->status->summary.err_sdcard |=  	           data->status->db.sdcard == error;  
  data->status->summary.err_db |=  	           data->status->db.database == error;
  data->status->summary.err_archive |=  	   data->status->db.archive == error;  
  data->status->summary.err_mqtt_publish |=        data->status->publish.publish == error;  // not used
  data->status->summary.err_mqtt_connect |=        data->status->publish.connect == error;  // not used
  data->status->summary.err_geodef |=	           data->status->measure.geodef  == error;  // not used
  data->status->summary.err_sensor |=	           data->status->measure.sensor  == error;
  data->status->summary.err_novalue |=             data->status->measure.novalue == error;
  data->status->summary.err_rtc |=  	           data->status->rtc == error;  
  data->status->summary.err_memory |=  	           data->status->db.memory_collision == error || data->status->db.no_heap_memory == error ||
                                                   data->status->publish.memory_collision == error || data->status->publish.no_heap_memory == error ||
                                                   data->status->measure.memory_collision == error || data->status->measure.no_heap_memory == error ||
                                                   data->status->udp.memory_collision == error || data->status->udp.no_heap_memory == error ||
                                                   data->status->gps.memory_collision == error || data->status->gps.no_heap_memory == error ||
                                                   data->status->now.memory_collision == error || data->status->now.no_heap_memory == error ||
                                                   data->status->nowsat.memory_collision == error || data->status->nowsat.no_heap_memory == error ||
                                                   data->status->memory_collision == error || data->status->no_heap_memory == error ;
  data->status->summary.err_rssi |=                data->status->nowsat.rssi == error;
}

// publish maint messages (support messages)
// connection message with station version
bool nowSatThread::publish_status_summary() {
  
  mqttMessage_t mqtt_message;
  mqtt_message.sent=true;

  // topic example
  //Topic: 1/maint/simcv4//1198190,4404111/agrmet/254,0,0/265,0,-,-/B01213
  
  strcpy(mqtt_message.topic,"1/");
  strcat(mqtt_message.topic,data->station->mqttmaintpath);
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,data->station->user);
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,data->station->ident);
  strcat(mqtt_message.topic,"/");
  if (strcmp(data->station->ident,"") == 0){
    strcat(mqtt_message.topic,data->station->longitude);
    strcat(mqtt_message.topic,",");
    strcat(mqtt_message.topic,data->station->latitude);
  }
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,data->station->network);
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,"254,0,0");
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,"265,0,-,-");
  strcat(mqtt_message.topic,"/");
  strcat(mqtt_message.topic,"B01213");
  
  // payload
  //Payload: {"t":"2025-05-04T14:45:00", "bs":"satellite", "b":"0b0000000000000001", "c":[0,0,0,0]}
  // "c" array is omitted at this time

  /*
  // timestamp can be added by rmap server
  // to add timestamp we need to enlarge payload by 13 bytes
  char jsontime[30];
  jsontime[0]=0;
  if (timeStatus() == timeSet){
    time_t messagetime=now();
    snprintf(jsontime,29,",\"t\":\"%04u-%02u-%02uT%02u:%02u:%02u\"",
	     year(messagetime), month(messagetime), day(messagetime),
  	     hour(messagetime), minute(messagetime), second(messagetime));
  }
  */
  // take in account error status only
  snprintf(mqtt_message.payload,MQTT_MESSAGE_LENGTH,"{\"bs\":\"%s\",\"b\":\"0b%d%d%d%d%d%d%d%d%d%d\"}"
	   //, jsontime
	   , data->station->boardslug

	   , data->status->summary.err_rssi
	   , data->status->summary.err_power_on
	   , data->status->summary.err_reboot	   
	   // , data->status->summary.err_georef	   
	   , data->status->summary.err_sdcard	   
	   , data->status->summary.err_db	   
	   , data->status->summary.err_archive
	   //, data->status->summary.err_mqtt_publish 
	   //, data->status->summary.err_mqtt_connect 
	   //, data->status->summary.err_geodef	   
	   , data->status->summary.err_sensor	   
	   , data->status->summary.err_novalue
	   , data->status->summary.err_rtc
	   , data->status->summary.err_memory
	   //,jsontime                            // omitted (payload too small)
	   );

  bool rc=nowPublish(mqtt_message);
  // return true if queued
  if (!rc){
    data->logger->notice("nowsat publish status summary");
  }
  return rc;
}

void nowSatThread::Begin()
{

  set_status_summary();

  if (bootCount == 0 ){

    config.channel=0;
    config.paired=false;
    error_count=0;
    last_state_update = 0;
    state = STATE_SAT_NONE;
    seq=0;
    transmissionCompleted = false ;
    channelchanged = false;
    
    uintptr_t start = (uintptr_t)&_rtc_data_start;
    uintptr_t end   = (uintptr_t)&_rtc_data_end;
    data->logger->notice(F("nowsat RTC used data: %d bytes on 8192 total"), (unsigned)(end - start));
  }

  // manage reset button in hardware (RESET_PIN)
  // if pressed after power on
  if(digitalRead(RESET_PIN) == LOW){
    data->logger->notice(F("nowsat new pairing requested by user"));
    if (write_local_config()){
      data->logger->notice(F("now config file written"));
    }else{
      data->logger->error(F("now Error writing config file"));
    }
  }

  if(read_local_config()){
    if (bootCount == 0 ){
      channel=config.channel;
    }
  }else{
    data->logger->error(F("nowsat failed reading config file"));
  }

  // Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  
  // ESP-Now Range Test: Real-World Results for ESP32 Devices
  // https://youtu.be/oz0a7Ur7nko?si=aUMBJ4SpeXTSMMPg
  /*
  esp_err_t err = esp_wifi_set_protocol(WIFI_IF_STA,WIFI_PROTOCOL_LR);
  if (err == ESP_OK) {
    data->logger->notice("nowsat Protocol successfully restricted to Long Range (LR) Mode successfully enabled!");
  } else {
    data->logger->notice("nowsat Failed to set protocol. Error code: %d", err);
  }
  */
  
  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    data->logger->notice("nowsat Error initializing ESP-NOW");
    return;
  }

  /*
  // Imposta la PMK globale
  // Se questa funzione fallisce o non viene chiamata, ESP-NOW userà una PMK di default della mesh,
  // compromettendo la sicurezza dell'intero ecosistema.
  if (esp_now_set_pmk(mia_pmk) == ESP_OK) {
    data->logger->notice("nowsat PMK impostata con successo!");
  } else {
    data->logger->notice("nowsat Errore nell'impostazione della PMK");
    return;
  }
  */
  
  // Once ESPNow is successfully Init, we will register for Send CB to
  // get the status of Trasnmitted packet
  esp_now_register_send_cb(esp_now_send_cb_t(OnDataSent));
  
  // Register for a callback function that will be called when data is received
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
  
  data->logger->notice("nowsat Boot number: %d paired: %T", bootCount,config.paired);

  if (config.paired){
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    // Aggiunge il master come peer specifico
    
    esp_now_peer_info_t peerInfo = {};
    memcpy(peerInfo.peer_addr, config.peerMac, 6);
    peerInfo.channel = 0;
    //peerInfo.ifidx = WIFI_IF_STA;  // Interfaccia usata (Station o AP)
    peerInfo.encrypt = false;         // enable with pioarduino only! tasmota configurated with no encryption
    //memcpy(peerInfo.lmk, mio_lmk, 16);
    
    if (esp_now_is_peer_exist(peerInfo.peer_addr)){
      data->logger->notice("nowsat boot peer broadcast già registrato");
    }else{    
      if (esp_now_add_peer(&peerInfo) == ESP_OK) {
	data->logger->notice("nowsat boot Master registered as fixed peer");      
	data->logger->notice("nowsat boot Pairing done!");
	config.paired=true;
      }else{
	data->logger->error("nowsat boot Error adding peer");
	config.paired=false;
      }
    }
  }

  //Increment boot number
  ++bootCount;  
}

void nowSatThread::Cleanup()
{
  data->logger->notice(F("nowsat Delete Thread %s %d"), GetName().c_str(), data->id);
  // todo disconnect and others
  data->status->nowsat.memory_collision=unknown;
  data->status->nowsat.no_heap_memory=unknown;
  delete this;
}

void nowSatThread::Run() {
  data->logger->notice(F("nowsat Starting Thread %s %d"), GetName().c_str(), data->id);

  mqttMessage_t message;
  bool skip=false;
  
  // wait for pairing
  while(!config.paired){    
    add_broadcast_peer();
    channel++;
    if (channel >13) channel=1;
    data->logger->notice("nowsat channel: %d",channel);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    
    data->logger->notice(F("nowsat wait for pairing"));
    delay(1000);
    if(have_to_write_config){
      config.channel=channel;
      if (write_local_config()){
	data->logger->notice(F("nowsat config file written"));
      }else{
	data->logger->error(F("nowsat Error writing config file"));
      }
      have_to_write_config=false;
    }    
  }

  // we need time in sync; without it no measure are done
  if (timeStatus() != timeSet){  
    // send null message to sync time
    message.sent=1;
    message.topic[0] = NULL;
    message.payload[0] = NULL;
    if(nowPublish(message)){
      config.channel=channel;
      if (write_local_config()){
	data->logger->notice(F("nowsat config file written"));
      }else{
	data->logger->error(F("nowsat Error writing config file"));
      }
    }else{
      skip=true;
      data->logger->error(F("nowsat sendig message for time sync"));
      channel++;
      if (channel >13) channel=1;
      data->logger->notice("nowsat channel: %d",channel);
    }
  }

  // at least one time check the queue until measure are done and the queue is empty
  bool atleastone=true;
  while((*data->state_measure != STATE_MEASURE_DONE) or (*data->state_db != STATE_DB_RECOVERY_DONE)  or atleastone){
    atleastone=false;
    // if there are no enough space left on the mqtt queue send it to the DB
    while (data->mqttqueue->NumSpacesLeft() <= QUEUE_SPACELEFT_PUBLISH){
      store();
    }

    // during the measure check the queue every 1 sec
    data->mqttqueue->Peek(&message, pdMS_TO_TICKS( 1000 ));     // wait for a new incoming message
    while(data->mqttqueue->Peek(&message, pdMS_TO_TICKS( 0 ))){
      if (!doRelay(message)) break;  	// publish message
      data->mqttqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));
    }
    while (data->recoveryqueue->Peek(&message, pdMS_TO_TICKS( 0 ))){
      if (message.sent==0 and message.topic[0] == NULL and message.payload[0] == NULL){
	data->recoveryqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));
	if(!data->dbqueue->Enqueue(&message,pdMS_TO_TICKS(0))){
	  data->logger->error(F("nowsat lost SYNC message for db: %s ; %s"),  message.topic, message.payload);
	}else{
	  data->logger->notice(F("nowsat SYNC message queued for db"));
	}
      }else{
	if (!doRelay(message,true)) break; 	// publish message
	data->recoveryqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));
	while(data->mqttqueue->Peek(&message, pdMS_TO_TICKS( 0 ))){
	  if (!doRelay(message)) break;  	// publish message
	  data->mqttqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));
	}
      }
    }
  }
  
  compute_status_summary();
  if (publish_status_summary()){
    set_status_summary();
  }else{
    data->logger->error(F("nowsat publish_status_summary"));
  }
  
  // check if we have to write config
  if(have_to_write_config){
    config.channel=channel;
    if (write_local_config()){
      data->logger->notice(F("nowsat config file written for channel change"));
    }else{
      data->logger->error(F("nowsat Error writing config file for channel change"));
    }
    have_to_write_config=false;
  }	

  // try to flush messages in queue
  data->logger->notice(F("nowsat mqtt     queue space left %d"),data->mqttqueue->NumSpacesLeft());
  data->logger->notice(F("nowsat recovery queue space left %d"),data->recoveryqueue->NumSpacesLeft());
  data->logger->notice(F("nowsat db       queue space left %d"),data->dbqueue->NumSpacesLeft());
  
  // if there messages on the mqtt queue send it to the DB
  bool timeout=false;
  time_t start=millis();
  while (!data->mqttqueue->IsEmpty() and !timeout){
    store();
    timeout=(millis()-start) > 10000;
  }
  
  // wait db queue to go empty
  timeout=false;
  start=millis();
  while (!data->dbqueue->IsEmpty() and !timeout){
    timeout=(millis()-start) > 10000;
    delay(100);
  }

  // here we want 0 meaaseges in queues
  data->logger->notice(F("nowsat mqtt     queue space left before sleep %d"),data->mqttqueue->NumSpacesLeft());
  data->logger->notice(F("nowsat db       queue space left before sleep %d"),data->dbqueue->NumSpacesLeft());
  
  // set RTC time
  if (timeStatus() == timeSet){  
    if (!data->frtosRTC->set(now())){
      data->logger->error("nowsat Setting RTC time from esp-now!");
    }
  }

  // checks for heap and stack
  //data->logger->notice(F("HEAP: %l"),esp_get_minimum_free_heap_size());
  if( esp_get_minimum_free_heap_size() < HEAP_MIN_WARNING){
    data->logger->error(F("free HEAP: %l"),esp_get_minimum_free_heap_size());
    data->status->nowsat.no_heap_memory=error;
  }
  
  //data->logger->notice(F("stack nowsat: %d"),uxTaskGetStackHighWaterMark(NULL));
  if(uxTaskGetStackHighWaterMark(NULL) < STACK_MIN_WARNING){
      data->logger->error(F("nowsat stack"));
      data->status->nowsat.memory_collision=error;
  }

  unsigned int sleeptime;
  if (skip){
    sleeptime=1;    
  }else{
    time_t counter = ((now() + (data->station->sampletime/2)) / data->station->sampletime);
    time_t nextreporttime = (counter+1) * data->station->sampletime -10;
    sleeptime = nextreporttime - now();
  }
  
  /*
  First we configure the wake up source
  We set our ESP32 to wake up every sampletime seconds
  */
  data->logger->notice("nowsat Setup ESP32 to sleep for %d seconds",sleeptime);
  esp_sleep_enable_timer_wakeup(sleeptime * S_TO_uS_FACTOR);

  /*
  Next we decide what all peripherals to shut down/keep on
  By default, ESP32 will automatically power down the peripherals
  not needed by the wakeup source, but if you want to be a poweruser
  this is for you. Read in detail at the API docs
  http://esp-idf.readthedocs.io/en/latest/api-reference/system/deep_sleep.html
  Left the line commented as an example of how to configure peripherals.
  The line below turns off all RTC peripherals in deep sleep.
  */
  //esp_deep_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_OFF);
  //data->logger->notice("nowsat Configured all RTC Peripherals to be powered down in sleep");
  
  /*
    Now that we have setup a wake cause and if needed setup the
    peripherals state in deep sleep, we can now start going to
    deep sleep.
  */
  
  data->logger->notice("nowsat I am going to sleep now");
  Serial.flush();
  //
  esp_deep_sleep_start();
  //data->logger->notice(F("nowsat This will never be printed"));

  // reboot if you comment line with deep sleep for debugging
  //delay(sleeptime*1000);
  //ESP.restart();
}

// get one message from publish queue and send it to the queue for DB
// but if it is a resend message (sent == true) skip it;
// now we have a separate queue for recovery so the check is no more required
void nowSatThread::store() {
  
  mqttMessage_t mqtt_message;

  if (data->mqttqueue->Dequeue(&mqtt_message, pdMS_TO_TICKS( 0 ))){;  // dequeue
    //if (mqtt_message.sent){
    //  data->logger->error(F("nowsat skip and do not store message sended before: %s ; %s"), mqtt_message.topic, mqtt_message.payload);
    //}else{
      if(data->dbqueue->Enqueue(&mqtt_message,pdMS_TO_TICKS(0))){
	data->logger->notice(F("nowsat skip and enqueue message for db: %s ; %s"), mqtt_message.topic, mqtt_message.payload);
      }else{
	data->logger->error(F("nowsat lost message for db: %s ; %s"), mqtt_message.topic, mqtt_message.payload);
      }
    //}
  }else{
    data->logger->error(F("nowsat getting message from mqtt queue"));
  }
}

// try to send message to the master and send the message to the DB queue
// only if it is required
// set recovery to true if the message come from recovery queue
bool nowSatThread::doRelay(mqttMessage_t mqtt_message, const bool recovery) {

  bool rc=false;
  bool resend = mqtt_message.sent;
  
  if(nowPublish(mqtt_message)){
    mqtt_message.sent=1;  // all done: flag as sent
    rc=true;
  }

  // if it was already sendend skip it and do do not store
  // if publish fail and come from recovery skip it and do do not store
  if (not resend and not (rc == false and recovery)) {
    if(!data->dbqueue->Enqueue(&mqtt_message,pdMS_TO_TICKS(0))){
      data->logger->error(F("nowsat lost message for db: %s ; %s"),  mqtt_message.topic, mqtt_message.payload);
    }
  }
  
  return rc;
}

// publish the message by radio with esp-now protocol
// is a blocking function waiting for the end of trasaction with a timeout control
// return the status of transmission
bool nowSatThread::nowPublish(mqttMessage_t mqtt_message) {

  bool rc=false;
    
  if (!config.paired) return rc;
  
  if (state != STATE_SAT_NONE and state != STATE_SAT_DATA_DONE){
    data->logger->notice(F("nowsat STATE not ready: %d, %d"),state, STATE_SAT_NONE);
    state = STATE_SAT_NONE;
    return rc;
  }

  if(state == STATE_SAT_PAIR_DONE) state = STATE_SAT_NONE;
    
  if (!config.paired or error_count > 10){
    data->logger->notice(F("nowsat paired %T  error count %d"),config.paired, error_count);
    
    channel++;
    channelchanged=true;
    if (channel >13) channel=1;
    data->logger->notice("nowsat channel: %d",channel);
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);
    if (!config.paired) delay(3000);
  }  

  transmissionCompleted = false;    
  // Create a struct_message called Readings to hold sensor readings
  message_data_crc outgoingMessage;
  outgoingMessage.message.type=99;
  outgoingMessage.message.seq = ++seq;
  
  // Set values to send
  outgoingMessage.message.mqttmessage=mqtt_message;
  
  outgoingMessage.crc = esp_rom_crc8_le(0, (const uint8_t*)&outgoingMessage.message, sizeof(outgoingMessage.message));
    
  // Send message via ESP-NOW
  esp_err_t result = esp_now_send(config.peerMac, (uint8_t *) &outgoingMessage, sizeof(outgoingMessage));
  if (result == ESP_OK) {
    data->logger->notice("nowsat outgoing message Queued for send");
    //error_count=0;
    state = STATE_SAT_DATA_SENDED;
    rc=true;

    //ATTESA CRITICA: Aspetta che la callback OnDataSent venga eseguita
    unsigned long startTimeout = millis();
    while (!transmissionCompleted) {
      delay(10);
      // Timeout di sicurezza (es. 1000ms) per evitare che l'ESP resti acceso all'infinito se il destinatario è spento
      if (millis() - startTimeout > TRANSACTION_TIMEOUT) {
	data->logger->error("nowsat Transaction timeout exceded!");
	rc=false;
	state = STATE_SAT_NONE;
	break;
      }
    }
  } else {
    data->logger->error("nowsat Error queueing the data");
    error_count++;
    state = STATE_SAT_NONE;
  }

  return rc;  
}
