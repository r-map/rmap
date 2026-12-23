#include "common.h"


// De-initialize/Reset SD Card
// https://github.com/greiman/SdFat/issues/351
void clearSD ()
{
  /*
  SPI.begin();
  SPI.beginTransaction(SPISettings(SPICLOCK, MSBFIRST, SPI_MODE0));
  SPI.transfer(0XFF);
  SPI.endTransaction();
  SPI.end()
  */
  
  byte sd = 0;
  uint8_t retry=0;
  digitalWrite(SS, LOW);
  while (sd != 0XFF && retry < 100)
  {
    retry++;
    SPI.beginTransaction(SPISettings(SPICLOCK, MSBFIRST, SPI_MODE0));
    sd = SPI.transfer(0XFF);
    SPI.endTransaction();
    //Serial.print("sd=");
    //Serial.println(sd);
  }
  digitalWrite(SS, HIGH);
}

// callback for data returned by sqlite
static int db_exec_callback(void* data, int argc, char **argv, char **azColName) {
  int i;
  for (i = 0; i<argc; i++){
    ((db_data_t *)data)->logger->notice(F("db SQL result %s = %s"), azColName[i], argv[i] ? argv[i] : "NULL");
  }
  return 0;
}

// execute one SQL sentence
int dbThread::db_exec( const char *sql) {
  char *zErrMsg = 0;
  data->logger->notice(F("db SQL exec: %s"),sql);
  long start = millis();
  int rc = sqlite3_exec(db, sql, db_exec_callback, data, &zErrMsg);
  if (rc != SQLITE_OK) {
    data->logger->notice(F("db SQL error: %s"), zErrMsg);
    sqlite3_free(zErrMsg);
  } else {
    data->logger->notice(F("db SQL operation done successfully"));
  }
  data->logger->notice(F("db SQL time taken: %l"),millis()-start);
  return rc;
}

// callback for data returned by sqlite obsolete sentence
static int db_obsolete_callback(void* result, int argc, char **argv, char **azColName) {
  time_t time=now() - SDRECOVERYTIME;
  //Serial.println(time);  
  //Serial.println(atoi(argv[0]));
  if (argv[0] != NULL ) {
    *(bool *)result = (atoi(argv[0]) < time);
  } else {
    *(bool *)result = false;
  }
  return 0;
}

// callback for data returned by sqlite
static int db_count_delayed_messages_callback(void* number, int argc, char **argv, char **azColName) {
  *((uint32_t *)number)= atoi(argv[0]);
  return 0;
}

// execute SQL sentence getting count result for messages not sent
int dbThread::db_count_delayed_messages(uint32_t& number) {
  char *zErrMsg = 0;
  int rc = sqlite3_exec(db, "SELECT COUNT(*) FROM messages WHERE sent = 0", db_count_delayed_messages_callback, &number, &zErrMsg);
  if (rc != SQLITE_OK) {
    data->logger->notice(F("db SQL error: %s"), zErrMsg);
    sqlite3_free(zErrMsg);
  } else {
    data->logger->notice(F("db SQL operation done successfully"));
  }
  return rc;
}

// execute one obsolete SQL sentence
bool dbThread::db_obsolete(bool& obsolete) {
  char *zErrMsg = 0;
  char sql[] = "SELECT MAX(datetime) FROM messages";
  data->logger->notice(F("db SQL exec: %s"),sql);
  long start = millis();
  
  int rc = sqlite3_exec(db, sql, db_obsolete_callback, &obsolete, &zErrMsg);
  if (rc != SQLITE_OK) {
    data->logger->error(F("db SQL error: %s"), zErrMsg);
    sqlite3_free(zErrMsg);
    obsolete=false;
    data->status->database=error;
  } else {
    data->logger->notice(F("db SQL operation done successfully, time taken: %l"),millis()-start);
  }

  //  if (obsolete){
  //    rc=db_remove();

  //    data->logger->notice(F("DROP TABLE"));    
  //    rc = db_exec("DROP TABLE messages");

  //    if (rc == SQLITE_OK){
  //      rc = db_exec("CREATE TABLE IF NOT EXISTS messages ( sent INT NOT NULL, datetime INT NOT NULL, topic TEXT NOT NULL , payload TEXT NOT NULL, PRIMARY KEY(datetime,topic))");
  //    }

  //  }

  return rc == SQLITE_OK;
}

// setup the databse opened by sqlite
void dbThread::db_setup(){

  //sqlite3_hard_heap_limit64(SQLITE_MEMORY);

  // The user-version is an integer that is available to applications
  // to use however they want.
  if(db_exec("PRAGMA user_version = 1;") != SQLITE_OK) {
    data->logger->error(F("db pragma user_version"));       
    data->status->database=error;
  }
  
  //When temp_store is FILE (1) temporary tables and indices are
  //stored in a file.
  if(db_exec("PRAGMA temp_store = FILE;") != SQLITE_OK) {
    data->logger->error(F("db pragma temp_store"));
    data->status->database=error;
  }

  // When synchronous is FULL (2), the SQLite database engine will use
  // the xSync method of the VFS to ensure that all content is safely
  // written to the disk surface prior to continuing. This ensures
  // that an operating system crash or power failure will not corrupt
  // the database. FULL synchronous is very safe, but it is also
  // slower.
  if(db_exec("PRAGMA synchronous = FULL;") != SQLITE_OK) {
    data->logger->error(F("db pragma synchronous"));       
    data->status->database=error;
  }

  // When secure_delete is on, SQLite overwrites deleted content with
  // zeros.  Applications that wish to avoid leaving forensic traces
  // after content is deleted or updated should enable the
  // secure_delete
  if(db_exec("PRAGMA secure_delete = FALSE;") != SQLITE_OK) {
    data->logger->error(F("db pragma secure_delete"));       
    data->status->database=error;
  }

  // When the locking-mode is set to EXCLUSIVE, the database
  // connection never releases file-locks.
  if(db_exec("PRAGMA locking_mode = EXCLUSIVE;") != SQLITE_OK) {
    data->logger->error(F("db pragma locking_mode"));       
    data->status->database=error;
  }
  
  // The journal_size_limit pragma may be used to limit the size of
  // rollback-journal and WAL files left in the file-system after
  // transactions or checkpoints.
  if(db_exec("PRAGMA journal_size_limit = 1000000 ;") != SQLITE_OK) {
    data->logger->error(F("db pragma journal_size_limit"));       
    data->status->database=error;
  }

  // The TRUNCATE journaling mode commits transactions by truncating
  // the rollback journal to zero-length instead of deleting it. On
  // many systems, truncating a file is much faster than deleting the
  // file since the containing directory does not need to be changed.
  if(db_exec("PRAGMA journal_mode = DELETE;") != SQLITE_OK) {
    data->logger->error(F("db pragma journal_mode"));       
    data->status->database=error;
  }
}


// migrate old data from DB (sqlite) to archive (file with fixed size record)
bool dbThread::data_purge(const bool flush=false, int nmessages=100){
  int rc;

  data->logger->notice(F("db Start purge"));       

  if (timeStatus() != timeSet) {
    data->logger->error(F("db purge time not set"));
    return false;
  }
  
  //The values emitted by the RETURNING clause are the values as seen
  //by the top-level DELETE, INSERT, or UPDATE statement

  char sql[100];
  //char sql[] = "DELETE FROM messages WHERE datetime < strftime('%s',?)";
  //char sql[] = "DELETE FROM messages WHERE pk IN (SELECT pk FROM messages WHERE datetime < strftime('%s',?) LIMIT 100)";
  if (flush) {
    strcpy(sql, "SELECT sent,topic,payload FROM messages");
  } else {
    strcpy(sql, "DELETE FROM messages WHERE datetime < strftime('%s',?) RETURNING sent,topic,payload LIMIT ?");
  }
  sqlite3_stmt* stmt; // will point to prepared stamement object
  rc=sqlite3_prepare_v2(
			db,             // the handle to your (opened and ready) database
			sql,            // the sql statement, utf-8 encoded
			strlen(sql),    // max length of sql statement
			&stmt,          // this is an "out" parameter, the compiled statement goes here
			nullptr);       // pointer to the tail end of sql statement (when there are 
                                        // multiple statements inside the string; can be null)
  if(rc != SQLITE_OK) {
    data->logger->error(F("db purge prepare: %s"),sqlite3_errmsg(db));
    data->status->database=error;
  } else {

    if (!flush) {
      char dtstart[20];
      time_t time=now() - SDRECOVERYTIME;
      snprintf(dtstart,20,"%04u-%02u-%02uT%02u:%02u:%02u",
	       year(time), month(time), day(time),
	       hour(time), minute(time), second(time));

      data->logger->notice(F("db purge data in DB from: %s"),dtstart);

      sqlite3_bind_text(
			stmt,                  // previously compiled prepared statement object
			1,                     // parameter index, 1-based
			dtstart,               // the data
			-1,                    // length of data
			SQLITE_STATIC);        // this parameter is a little tricky - it's a pointer to the callback
                                               // function that frees the data after the call to this function.
                                               // It can be null if the data doesn't need to be freed, or like in this case,
                                               // special value SQLITE_STATIC (data will be freed automatically).

      sqlite3_bind_int(
		       stmt,                  // previously compiled prepared statement object
		       2,                     // parameter index, 1-based
		       (int)nmessages);       // the data

    }

    uint16_t recbuffer=0;
    while(1) {
      mqttMessage_t message;
      // fetch a row's status
      rc = sqlite3_step(stmt);
      if(rc == SQLITE_ROW) {
	memset(&message, 0, sizeof(message));
	message.sent = (uint8_t)sqlite3_column_int(stmt, 0);
	strcpy(message.topic, (const char*)sqlite3_column_text(stmt, 1));
	strcpy(message.payload, (const char*)sqlite3_column_text(stmt, 2));
	if (archiveFile) {
	  data->logger->trace(F("db try save message in archive %T:%s:%s"),message.sent,message.topic,message.payload);       
	  if (archiveFile.write((uint8_t *)&message,sizeof(mqttMessage_t)/sizeof(uint8_t))) {
	    data->logger->trace(F("db saved message in archive"));       
	    if (recbuffer > 1000){
	      archiveFile.flush();
	      data->logger->notice(F("db flush messages to archive file"));       
	      recbuffer=0;
	      data->status->archive=ok;
	    }
	    recbuffer++;
	  } else {
	    data->logger->error(F("db save message in archive %T:%s:%s"),message.sent,message.topic,message.payload);
	    data->status->archive=error;
	  }
	} else {
	  data->logger->error(F("db skip message for archive %s:%s"),message.topic,message.payload);       
	  data->status->archive=error;
	}
	
      } else if(rc == SQLITE_DONE) {
	rc  = SQLITE_OK;
	break;
      } else {
	data->logger->error(F("db purge getting values from DB: %s"),sqlite3_errmsg(db));       
	data->status->database=error;
	break;
      }
    }
  }

  archiveFile.flush();
  sqlite3_finalize(stmt);

  if (flush) {
    if(!db_remove()) data->logger->error(F("db removing old DB"));
  }
  
  data->logger->notice(F("db purge values in DB Ended"));        
  return rc  == SQLITE_OK;
}


// start finite state machine if required by RPC
bool dbThread::recovery(){

  struct tm dtstart = {0};
  if (strptime(rpcrecovery.dtstart, "%Y-%m-%dT%H:%M:%S", &dtstart) == NULL) return false;
  time_t start = mktime(&dtstart);             // 0 is for missed parameter
  if (start < now()-(SDRECOVERYTIME+180)) {    // check if start datettime intercetpt archive with tollerance
    setEventArchiveRecovery();                 // send an init event to the archive finite state machine
  }

  struct tm dtend = {0};
  if (strptime(rpcrecovery.dtend, "%Y-%m-%dT%H:%M:%S", &dtend) == NULL) return false;  
  time_t end = mktime(&dtstart);               // 0 is for missed parameter

  // send not sended messages only; is default for DB so it is a noop
  if (start == 0 and end == 0) return true;
  
  if (end >= now()-(SDRECOVERYTIME-180)) {     // check if end datetine intercetpt DB with tollerance
    setEventDbRecovery();                      // send an init event to the DB finite state machine
  }
  return true;
}

// set the event for the finite state machine
// this event start the machine
void dbThread::setEventArchiveRecovery(){
  if (archive_recovery_state == ARCHIVE_RECOVERY_NONE) archive_recovery_state = ARCHIVE_RECOVERY_INIT;
  data->logger->notice(F("db set event archive recovery"));
}

archive_recovery_state_t dbThread::getArchiveRecoveryState(){
  return archive_recovery_state;
}

bool dbThread::archive_recovery(){

  time_t datetime;

  switch (archive_recovery_state) {

  case ARCHIVE_RECOVERY_NONE:                   // noop
    break;
      
  case ARCHIVE_RECOVERY_INIT:                   // initialize the machine

    archive_recovery_run=true;

    // open archive on sd card for read
    archiveRecoveryFile = SD.open(SDCARD_ARCHIVE_FILE_NAME, FILE_READ);
    if (!archiveRecoveryFile){
      data->logger->error(F("db failed to open archive file for read"));
      archive_recovery_state=ARCHIVE_RECOVERY_END;
      break;
    }
    data->logger->notice(F("db archive file opened for read"));

    // decode start and end datettime in UNIX time
    {
      struct tm dtstart = {0};
      strptime(rpcrecovery.dtstart, "%Y-%m-%dT%H:%M:%S", &dtstart);
      archive_recovery_start = mktime(&dtstart);       // 0 is for missed parameter
    }

    {
      struct tm dtend = {0};
      strptime(rpcrecovery.dtend, "%Y-%m-%dT%H:%M:%S", &dtend);
      archive_recovery_end = mktime(&dtend);          // 0 is for missed parameter
    }
    if (archiveRecoveryFile.available() >= sizeof(mqttMessage_t)/sizeof(uint8_t)){
      archive_recovery_state=ARCHIVE_RECOVERY_READ_MESSAGE;
      break;
    }

    archive_recovery_state=ARCHIVE_RECOVERY_END;
    break;
    
  case ARCHIVE_RECOVERY_READ_MESSAGE:           // read one message from archive file

    {
      bool endoffile=false;
      bool skip=false;
      do {
	uint8_t byteread=archiveRecoveryFile.read((uint8_t *)&archive_recovery_message,sizeof(mqttMessage_t)/sizeof(uint8_t));
	
	if (byteread == sizeof(mqttMessage_t)/sizeof(uint8_t)) {
	  data->logger->trace(F("db read message from archive %T:%s:%s"),
			      archive_recovery_message.sent,archive_recovery_message.topic,archive_recovery_message.payload);       
	} else {
	  if (byteread>0) {
	    data->status->archive=error;
	    data->logger->error(F("db read message from archive"));
	  }else{
	    data->logger->notice(F("db archive end of file"));
	  }
	  endoffile=true;	
	}

	if (archive_recovery_start == 0 and archive_recovery_end == 0)
	  skip= archive_recovery_message.sent; // skip sended messages if requested by RPC
 
      } while (skip and !endoffile);

      if (endoffile){
	archive_recovery_state=ARCHIVE_RECOVERY_END;
      }else{	
	archive_recovery_state=ARCHIVE_RECOVERY_FILTER;
      }
    }
    
    break;

  case ARCHIVE_RECOVERY_FILTER:
    
    {
      StaticJsonDocument<32+MQTT_MESSAGE_LENGTH> doc;
      DeserializationError jserror = deserializeJson(doc,(const char*) archive_recovery_message.payload,MQTT_MESSAGE_LENGTH);

      if (jserror) {
	data->logger->error(F("db failed to deserialize archive payload json %s"),jserror.c_str());
	data->status->archive=error;
	archive_recovery_state=ARCHIVE_RECOVERY_END;
	break;
      }
      
      if (!doc.containsKey("t")){
	data->logger->error(F("db datetime missed in archive payload"));
	data->status->archive=error;
	archive_recovery_state=ARCHIVE_RECOVERY_END;
	break;
      }
            
      {
	struct tm dt = {0};
	strptime(doc["t"], "%Y-%m-%dT%H:%M:%S", &dt);
	datetime = mktime(&dt);
      }

      // we suppose the archive is ordered by datetime !
      if (datetime > archive_recovery_end and archive_recovery_end != 0) {
	archive_recovery_state=ARCHIVE_RECOVERY_END;
	break;
      }
      
      if (datetime < archive_recovery_start) {
	archive_recovery_state=ARCHIVE_RECOVERY_READ_MESSAGE;
	break;
      }
      
      /*           already skipped
      if (archive_recovery_message.sent and archive_recovery_start == 0){
	data->logger->notice(F("db skip message from archive %s:%s"),archive_recovery_message.topic,archive_recovery_message.payload);   
	archive_recovery_state=ARCHIVE_RECOVERY_READ_MESSAGE;
	break;
      }
      */

      archive_recovery_state=ARCHIVE_RECOVERY_PUBLISH;
      break;
 
    }
    
    break;
    
  case ARCHIVE_RECOVERY_PUBLISH:
	
    if (data->recoveryqueue->NumSpacesLeft() <= QUEUE_SPACELEFT_RECOVERY){
      data->logger->warning(F("db archive recovery no space in mqtt queue"));   
      archive_recovery_run=false;
      break;
    }
    
    data->logger->notice(F("db archive recovery queuing message for publish %s:%s"),archive_recovery_message.topic,archive_recovery_message.payload);
    archive_recovery_message.sent=true;    // prevent publish task requeue for archive
    if(!data->recoveryqueue->Enqueue(&archive_recovery_message,pdMS_TO_TICKS(0))){
      data->logger->warning(F("db archive recovery message for publish not queued"));
      archive_recovery_run=false;
      break;
    }

    archive_recovery_run=true;
    archive_recovery_state=ARCHIVE_RECOVERY_READ_MESSAGE;
    break;
    
  case ARCHIVE_RECOVERY_END:
        
    archive_recovery_run=false;
    archiveRecoveryFile.close();
    data->logger->notice(F("db archive file closed"));
    archive_recovery_state=ARCHIVE_RECOVERY_NONE;
    break;
  }
  return archive_recovery_run;
}

// set the event for the finite state machine
// this event start the machine
void dbThread::setEventDbRecovery(){
  if (db_recovery_state == DB_RECOVERY_NONE) db_recovery_state = DB_RECOVERY_INIT;
  data->logger->notice(F("db set event DB recovery"));
}

db_recovery_state_t dbThread::getDbRecoveryState(){
  return db_recovery_state;
}

// finite state machine for recovery RPC from DB
// split the query to DB in subquery by DB_RECOVERY_TIMESTEP
// the machine is runned query by query, step by step
bool dbThread::db_recovery(){

  time_t datetime;

  switch (db_recovery_state) {

  case DB_RECOVERY_NONE:                   // noop
    break;
      
  case DB_RECOVERY_INIT:                   // initialize the machine

    db_recovery_run=true;

    {
      struct tm dtstart = {0};
      struct tm dtend = {0};
      
      if (strptime(rpcrecovery.dtstart, "%Y-%m-%dT%H:%M:%S", &dtstart) == NULL){
	db_recovery_state=DB_RECOVERY_END;
	break;
      }
      if (strptime(rpcrecovery.dtend, "%Y-%m-%dT%H:%M:%S", &dtend) == NULL){
	db_recovery_state=DB_RECOVERY_END;
	break;
      }
      
      db_recovery_start = mktime(&dtstart);       // 0 is for missed parameter
      db_recovery_end = mktime(&dtend);           // 0 is for missed parameter
    }
    db_recovery_step_start=db_recovery_start;
    db_recovery_step_end=db_recovery_start+DB_RECOVERY_TIMESTEP;
    
    db_recovery_state=DB_RECOVERY_SET_MESSAGE;
    break;
    
  case DB_RECOVERY_STEP:

    db_recovery_step_start=db_recovery_step_start+DB_RECOVERY_TIMESTEP;
    db_recovery_step_end=db_recovery_step_end+DB_RECOVERY_TIMESTEP;

    db_recovery_run=true;
    db_recovery_state=DB_RECOVERY_SET_MESSAGE;
    break;
    
    
  case DB_RECOVERY_SET_MESSAGE:

    if (db_recovery_step_start > db_recovery_end and db_recovery_end != 0) {
      db_recovery_state=DB_RECOVERY_END;
      break;
    }

    if (db_recovery_step_start >= now() and db_recovery_start == 0) {
      db_recovery_state=DB_RECOVERY_END;
      break;
    }

    if (db_recovery_step_end > db_recovery_end and db_recovery_end != 0) {
      db_recovery_step_end = db_recovery_end;
    }
    
    rpcRecovery_t rpcrecoverystep;     // step for recovery RPC on db
    snprintf(rpcrecoverystep.dtstart,sizeof(rpcrecoverystep.dtend),"%04u-%02u-%02uT%02u:%02u:%02u",
	     year(db_recovery_step_start), month(db_recovery_step_start), day(db_recovery_step_start),
	     hour(db_recovery_step_start), minute(db_recovery_step_start), second(db_recovery_step_start));
    snprintf(rpcrecoverystep.dtend,sizeof(rpcrecoverystep.dtend),"%04u-%02u-%02uT%02u:%02u:%02u",
	     year(db_recovery_step_end), month(db_recovery_step_end), day(db_recovery_step_end),
	     hour(db_recovery_step_end), minute(db_recovery_step_end), second(db_recovery_step_end));

    if (data_set_recovery(rpcrecoverystep)){
      db_recovery_state=DB_RECOVERY_STEP;       // done
    }else{
      db_recovery_state=DB_RECOVERY_SET_MESSAGE;    // go to retry
    }
    db_recovery_run=false;
    break;
    
  case DB_RECOVERY_END:
        
    db_recovery_run=false;
    db_recovery_state=DB_RECOVERY_NONE;
    break;

  }
  return db_recovery_run;
}


// set data in specific datetime range as unsent for recovery
// of messages (set flag for retrasmission)
bool dbThread::data_set_recovery(rpcRecovery_t rpcrecoverystep){
  int rc;
  data->logger->notice(F("db set recovery started: %s ; %s"), rpcrecoverystep.dtstart, rpcrecoverystep.dtend);       

  char sql[] = "UPDATE messages SET sent = false WHERE datetime BETWEEN  strftime('%s',?) and strftime('%s',?)";
  //char sql[] = "UPDATE messages SET sent = false WHERE datetime strftime('%s',?))";
    
  sqlite3_stmt* stmt; // will point to prepared stamement object
  rc=sqlite3_prepare_v2(
			db,             // the handle to your (opened and ready) database
			sql,            // the sql statement, utf-8 encoded
			strlen(sql),    // max length of sql statement
			&stmt,          // this is an "out" parameter, the compiled statement goes here
			nullptr);       // pointer to the tail end of sql statement (when there are 
                                        // multiple statements inside the string; can be null)
  if(rc != SQLITE_OK) {
    data->logger->error(F("db set recovery prepare"));
    data->status->database=error;
  } else {

    sqlite3_bind_text(
		      stmt,                  // previously compiled prepared statement object
		      1,                     // parameter index, 1-based
		      rpcrecoverystep.dtstart,   // the data
		      -1,                    // length of data
		      SQLITE_STATIC);        // this parameter is a little tricky - it's a pointer to the callback
                                             // function that frees the data after the call to this function.
                                             // It can be null if the data doesn't need to be freed, or like in this case,
                                             // special value SQLITE_STATIC (data will be freed automatically).

    sqlite3_bind_text(
		      stmt,                  // previously compiled prepared statement object
		      2,                     // parameter index, 1-based
		      rpcrecoverystep.dtend,     // the data
		      -1,                    // length of data
		      SQLITE_STATIC);        // this parameter is a little tricky - it's a pointer to the callback
                                             // function that frees the data after the call to this function.
                                             // It can be null if the data doesn't need to be freed, or like in this case,
                                             // special value SQLITE_STATIC (data will be freed automatically).    
    rc = sqlite3_step(stmt);
    
    if(rc == SQLITE_DONE) {
      rc  = SQLITE_OK;
    } else {
      data->logger->error(F("db set recovery setting sent flag in DB: %s"),sqlite3_errmsg(db));       
      data->status->database=error;
    }
  }
  sqlite3_finalize(stmt);
  data->logger->notice(F("db set recovery ended: setted sent flag in DB"));        
  return rc  == SQLITE_OK;
}

// when activated scan the DB for unsent messages and schedule a burst
// of messages for retrasmission
bool dbThread::data_recovery(void){
  int rc;
  mqttMessage_t message;
  bool somedata = false;
  
  // is time to run ?
  if (!run_data_recovery){
    data->state = STATE_DB_RECOVERY_DONE;
    return true;
  }
  data->logger->notice(F("db recovery from DB started"));

  // Retry to run the next time waiting to run for the queue go empty.
  // We can have messages in transit (queued) so we can requeue
  // messages for more than one time without this check.
  // This does not fully solve the problem because there may be
  // messages in transit in the dbqueue queue but with less probability.
  // We use this check in any case if the transaction management fail
  if (!data->recoveryqueue->IsEmpty()){
    data->logger->warning(F("db recovery skip: queue is not empty"));
    data->state = STATE_DB_RECOVERY_DONE;
    return true;
  }
  
  run_data_recovery=false;
  
  char dtstart[20];
  time_t time=now()- SDRECOVERYTIME;
  snprintf(dtstart,20,"%04u-%02u-%02uT%02u:%02u:%02u",
	   year(time), month(time), day(time),
	   hour(time), minute(time), second(time));
  
  // select DATA_BURST_RECOVERY unsent messages
  //char sql[] = "SELECT sent,topic,payload  FROM messages WHERE sent = 0 AND datetime > strftime('%s',?) ORDER BY datetime LIMIT ?";
  char sql[] = "SELECT sent,topic,payload  FROM messages WHERE sent = 0 AND datetime > strftime('%s',?) LIMIT ?";
    
  sqlite3_stmt* stmt; // will point to prepared stamement object
  rc=sqlite3_prepare_v2(
			db,             // the handle to your (opened and ready) database
			sql,            // the sql statement, utf-8 encoded
			strlen(sql),    // max length of sql statement
			&stmt,          // this is an "out" parameter, the compiled statement goes here
			nullptr);       // pointer to the tail end of sql statement (when there are 
                                        // multiple statements inside the string; can be null)
  if(rc != SQLITE_OK) {
    data->logger->error(F("db recovery prepare select data from DB: %s"),sqlite3_errmsg(db));   
    data->status->database=error;
  } else {


    sqlite3_bind_text(
		      stmt,                  // previously compiled prepared statement object
		      1,                     // parameter index, 1-based
		      dtstart,               // the data
		      -1,                    // length of data
		      SQLITE_STATIC);
    
    sqlite3_bind_int(
		     stmt,                  // previously compiled prepared statement object
		     2,                     // parameter index, 1-based
		     (int)DATA_BURST_RECOVERY);    // the data
    
    while(1) {
      // fetch a row's status
      rc = sqlite3_step(stmt);
      if(rc == SQLITE_ROW) {
	message.sent = (uint8_t)sqlite3_column_int(stmt, 0);
	strcpy(message.topic, (const char*)sqlite3_column_text(stmt, 1));
	strcpy(message.payload, (const char*)sqlite3_column_text(stmt, 2));
	
	data->logger->notice(F("db recovery queuing message for publish %s:%s"),message.topic,message.payload);       
	if(!data->recoveryqueue->Enqueue(&message,pdMS_TO_TICKS(0))){
	  data->logger->warning(F("db recovery message for publish not queued"));
	}else{
	  somedata=true;
	}
      } else if(rc == SQLITE_DONE) {
	rc  = SQLITE_OK;
	break;
      } else {
	data->logger->error(F("db recovery getting values from DB: %s"),sqlite3_errmsg(db));       
	data->status->database=error;
	break;
      }
    }
    sqlite3_finalize(stmt);
  }

  if (somedata){
    // to solve the problem of messages in transit in the dbqueue we use a special
    // message  to close the recovery burst messages
    message.sent=0;
    message.topic[0]=NULL;
    message.payload[0]=NULL;
    if(!data->recoveryqueue->Enqueue(&message,pdMS_TO_TICKS(0))){
      data->logger->error(F("db recovery SYNC message for publish not queued"));
    }else{
      data->logger->notice(F("db recovery SYNC message for publish queued"));
      status_data_recovery=true;     // the recovery transaction is started
    }
  }
  
  data->logger->notice(F("db End recovery from DB"));
  data->state = STATE_DB_RECOVERY_DONE;
  return rc == SQLITE_OK;
}


bool dbThread::db_remove(){

  // close sqlite3 DB, SDcard
  data->logger->notice(F("db close DB"));       
  sqlite3_close_v2(db);

  data->logger->notice(F("db remove DB from SDcard"));       
  SD.remove("/stima.db");

  if (sqlite3_open("/sd/stima.db", &db)==SQLITE_OK){
    data->logger->notice(F("db DB begin OK"));       
    // create table
    db_exec("CREATE TABLE IF NOT EXISTS messages ( sent INT NOT NULL, datetime INT NOT NULL, topic TEXT NOT NULL , payload TEXT NOT NULL, PRIMARY KEY(datetime,topic))");

    // create index on datetime
    db_exec("CREATE INDEX ts ON messages(datetime)");

    // create index on sent
    db_exec("CREATE INDEX status ON messages(sent)");

    // setup for the DB
    db_setup();
    return true;
  } else {
    data->logger->error(F("db DB open: %s"),sqlite3_errmsg(db));       
    // close open things
    sqlite3_close_v2(db);
    SD.end();
    data->status->database=error;
    return false;
  }
}



// re/start SDcard and sqlite management
// https://www.reddit.com/r/esp32/comments/qilboy/is_there_a_way_to_reset_a_microsd_card_from/
// https://forum.arduino.cc/t/resolved-how-can-i-reboot-an-sd-card/349700
bool dbThread::db_restart(){

  // close sqlite3 DB, SDcard
  data->logger->error(F("db close DB and SDcard"));       
  sqlite3_close_v2(db);
  sqlite3_shutdown();

  // if loggin on SDcard is enabled close logging file
  #if (ENABLE_SDCARD_LOGGING)      
  data->logFile->close();
  #endif

  SD.end();

  SPI.begin(SCK, MISO, MOSI, SS); //SCK, MISO, MOSI, SS
  SPI.setDataMode(SPI_MODE0);
  bool s = SD.begin(SS,SPI,SPICLOCK, "/sd",SDMAXFILE, false);
  if (!s){
    data->logger->error(F("db SD begin"));       
    SD.end();
    delay(1000);
    clearSD();
    delay(1000);
    s = SD.begin(SS,SPI,SPICLOCK, "/sd",SDMAXFILE, false);
  }

  // if loggin on SDcard is enabled reopen logging file
  #if (ENABLE_SDCARD_LOGGING)      
  logFile = SD.open(SDCARD_LOGGING_FILE_NAME, FILE_APPEND);
  data->logFile = &logFile;
  data->logger->notice(F("db logging file reopended"));       
  #endif

  data->logger->notice(F("db SD begin"));

  // sqlite use pre allocated memory
  if (sqlite3_config(SQLITE_CONFIG_HEAP, sqlite_memory, SQLITE_MEMORY, 32)!=SQLITE_OK){
    data->logger->error(F("db sqlite3_config: %s"),sqlite3_errmsg(db));
    data->status->database=error;
    return false;
  }

  //initialize sqlite
  if(sqlite3_initialize()!=SQLITE_OK){
    data->logger->error(F("db sqlite3_initialize"));
    data->status->database=error;
    return false;
  }

  if (sqlite3_open("/sd/stima.db", &db)==SQLITE_OK){
    data->logger->notice(F("db DB begin OK"));       
    // setup for the DB
    db_setup();
    return true;
  }else{
    data->logger->error(F("db DB open: %s"),sqlite3_errmsg(db));       
    // close open things
    sqlite3_close_v2(db);
    SD.end();
    data->status->database=error;
    return false;
  }
}


// insert or replace a record in DB
bool dbThread::doDb(const mqttMessage_t& message) {
  
  int rc;
  char sql[] = "INSERT OR REPLACE INTO messages VALUES (?, strftime('%s',?), ?, ?)";
  sqlite3_stmt* stmt; // will point to prepared stamement object
  
  sqlite3_prepare_v2(
		     db,             // the handle to your (opened and ready) database
		     sql,            // the sql statement, utf-8 encoded
		     strlen(sql),    // max length of sql statement
		     &stmt,          // this is an "out" parameter, the compiled statement goes here
		     nullptr);       // pointer to the tail end of sql statement (when there are 
                                     // multiple statements inside the string; can be null)
  
  char dt[20];   //"YYYY-MM-GGTHH:MM:SS";
  char tmppayload[MQTT_MESSAGE_LENGTH];

  strncpy(tmppayload, message.payload, MQTT_MESSAGE_LENGTH);

  StaticJsonDocument<32> doc;
  DeserializationError jserror = deserializeJson(doc,tmppayload,MQTT_MESSAGE_LENGTH);

  if (!jserror) {
    if (doc.containsKey("t")){
      strncpy(dt, doc["t"],20);
    }else{
      data->logger->error(F("db datetime missed in payload"));    // status messages from satellite do not have time
      //data->status->database=error;
      return true;
    }
  } else {
    data->logger->error(F("db failed to deserialize payload json %s"),jserror.c_str());
    data->status->database=error;
    return true;
  }
  
  sqlite3_bind_int(
		   stmt,                  // previously compiled prepared statement object
		   1,                     // parameter index, 1-based
		   (int)message.sent);    // the data
  
  sqlite3_bind_text(
		    stmt,                  // previously compiled prepared statement object
		    2,                     // parameter index, 1-based
		    dt,                    // the data
		    -1,                    // length of data
		    SQLITE_STATIC);        // this parameter is a little tricky - it's a pointer to the callback
                                           // function that frees the data after the call to this function.
                                           // It can be null if the data doesn't need to be freed, or like in this case,
                                           // special value SQLITE_STATIC (data will be freed automatically).
					  
  sqlite3_bind_text(stmt, 3, message.topic,   -1, SQLITE_STATIC);
  sqlite3_bind_text(stmt, 4, message.payload, -1, SQLITE_STATIC);

  //CriticalSection::SuspendScheduler();
  rc = sqlite3_step(stmt); // you'll want to check the return value, read on...
  //CriticalSection::ResumeScheduler();
  
  if (rc != SQLITE_DONE) {
    data->status->database=error;
    data->logger->error(F("db inserting values in DB: %s"),sqlite3_errmsg(db));       

    sqlite3_finalize(stmt);
    sqlite_status=false;
    count_insert_retry++;
    if (count_insert_retry > 3){
      count_insert_retry=0;

      // we can filter by error code
      //switch (sqlite3_errcode(db)) {
      //case SQLITE_ERROR:   // Generic SQL error or missing database
      //case SQLITE_INTERNAL // Internal logic error in SQLite
      //case SQLITE_IOERR    // Some kind of disk I/O error occurred
      //case SQLITE_CORRUPT  // The database disk image is malformed

      // reset not usable db; should be corrupted; we lost messages in DB but for a working station we try to restart
      data->logger->error(F("db remove not usable DB"));
      sqlite_status=db_remove();
      if(!sqlite_status) data->logger->error(F("db removing not usable DB"));

      //break;
      //}
   
    }
    delay(DISPLAY_PERIOD*1000+1000);    // make space for other threads before retry and time to notify error in summary
    return false;   // go for retry
  }

  sqlite3_finalize(stmt);
  sqlite_status=true;
  data->status->database=ok;  
  data->logger->notice(F("db Data saved on SD %s:%s"),message.topic,message.payload);       
  return true;
}    


using namespace cpp_freertos;

dbThread::dbThread(db_data_t* db_data)
  : Thread{"DB", TASK_DB_STACK_SIZE, TASK_DB_PRIORITY
            # if portNUM_PROCESSORS > 1
            ,1  // if multicore 1 indicate the index number of the CPU which the task should be pinned to
            #endif
          }
    ,data{db_data}
{
  //data->logger->notice("Create Thread %s %d", GetName().c_str(), data->id);
  data->status->database=unknown;
  data->status->memory_collision=ok;
  data->status->no_heap_memory=ok;
  sqlite_status=false;
  count_insert_retry=0;
  archive_recovery_state = ARCHIVE_RECOVERY_NONE;  
  db_recovery_state = DB_RECOVERY_NONE;
  run_data_recovery=false;
  status_data_recovery=false;
  data->state = STATE_DB_NONE;

  //Start();
};

dbThread::~dbThread()
{
  # if portNUM_PROCESSORS > 1  
  free(sqlite_memory);
  #endif  
}

void dbThread::Cleanup()
{
  data->logger->notice("Delete Thread %s %d", GetName().c_str(), data->id);
  data->status->database=unknown;
  data->status->memory_collision=unknown;
  data->status->no_heap_memory=unknown;
  data->state = STATE_DB_RECOVERY_DONE;     // needed by now_sat thread
  
  sqlite3_close(db);
  archiveFile.close();
  delete this;
}

void dbThread::Run() {
  data->logger->notice("Starting Thread %s %d", GetName().c_str(), data->id);

  data->state = STATE_DB_SDCARD;
  
  # if portNUM_PROCESSORS > 1  
  //data->logger->notice(F("db largest free block %l"),heap_caps_get_largest_free_block(MALLOC_CAP_DEFAULT));
  sqlite_memory= ps_malloc(SQLITE_MEMORY);
  if (sqlite_memory == 0){
    data->logger->error(F("sqlite3 memory malloc"));
    data->status->database=error;
  }
  #else
  sqlite_memory = sqlite_static_memory;
  #endif
  
  if (SD.cardType() == CARD_NONE) {
    SPI.begin(SCK, MISO, MOSI, SS); //SCK, MISO, MOSI, SS
    //SPI.setDataMode(SPI_MODE3);
    //bool begin(uint8_t ssPin=SS, SPIClass &spi=SPI, uint32_t frequency=SPICLOCK, const char * mountpoint="/sd", uint8_t max_files=5, bool format_if_empty=false)
    if (SD.begin(SS,SPI,SPICLOCK, "/sd",SDMAXFILE, true)){
      data->logger->notice(F("db SD mount OK"));
      data->status->sdcard=ok;
    }else{
      data->logger->error(F("db SD mount"));
      data->status->sdcard=error;
      return;     // without SD card terminate the thread
    }
  }

  // open and write info.dat file
  File infoFile = SD.open(SDCARD_INFO_FILE_NAME, FILE_WRITE);
  if (!infoFile){
    data->logger->error(F("db failed to open info file for writing"));
    data->status->archive=error;
  }else{
    infoFile.print(data->station->user);
    infoFile.print("/");
    infoFile.print(data->station->stationslug);
    infoFile.print("/");
    infoFile.println(data->station->boardslug);
    infoFile.println(MAJOR_VERSION);
    infoFile.println(MINOR_VERSION);
    infoFile.println("");
    infoFile.println(MQTT_ROOT_TOPIC_LENGTH+MQTT_SENSOR_TOPIC_LENGTH);
    infoFile.println(MQTT_MESSAGE_LENGTH);
    infoFile.println(1);
  }
  infoFile.close();
  
  // open archive on sd card
  archiveFile = SD.open(SDCARD_ARCHIVE_FILE_NAME, FILE_APPEND);
  if (!archiveFile){
    data->logger->error(F("db failed to open archive file for appending"));
    data->status->archive=error;
  }else{
    data->status->archive=ok;
  }

  data->state = STATE_DB_SQLITE;
  
  // sqlite use sqlite_memory pre allocated memory
  if (sqlite3_config(SQLITE_CONFIG_HEAP, sqlite_memory, SQLITE_MEMORY, 32)!=SQLITE_OK){
    data->logger->error(F("db sqlite3_config: %s"),sqlite3_errmsg(db));
    data->status->database=error;
    return;
  }

  //initialize sqlite
  if(sqlite3_initialize()!=SQLITE_OK){
    data->logger->error(F("db sqlite3_initialize"));
    data->status->database=error;
    return;
  }

  // open DB
  if ((sqlite3_open("/sd/stima.db", &db)!=SQLITE_OK)){
    data->logger->error(F("db DB open"));
    data->status->database=error;
    return;
  }

  // create table
  if(db_exec("CREATE TABLE IF NOT EXISTS messages ( sent INT NOT NULL, datetime INT NOT NULL, topic TEXT NOT NULL , payload TEXT NOT NULL, PRIMARY KEY(datetime,topic))"
	     ) != SQLITE_OK) {
    //sqlite3_close(db);
    //SD.end();
    //return;
  }

  // create index on datetime
  if(db_exec("CREATE INDEX ts ON messages(datetime)") != SQLITE_OK) {
    //sqlite3_close(db);
    //SD.end();
    //return;
  }

  // create index on sent
  if(db_exec("CREATE INDEX status ON messages(sent)") != SQLITE_OK) {
    //sqlite3_close(db);
    //SD.end();
    //return;
  }

  // setup for the DB
  db_setup();
  
  /*
  //int rc = db_exec(db, "SELECT datetime(datetime,'unixepoch'),topic,payload  FROM messages",data);
  int rc = db_exec(db, "SELECT sent,topic,payload  FROM messages WHERE sent = 0 ORDERED BY datetime",data);
  if (rc != SQLITE_OK) {
    data->logger->error(F("select all to be sent in DB"));   
  }
  */
 
  int rc;
  mqttMessage_t message;

  data->logger->notice(F("db Total number of record in DB"));       
  rc = db_exec("SELECT COUNT(*) FROM messages");
  if (rc != SQLITE_OK) {
    data->logger->error(F("db select count"));   
    data->status->database=error;
  }

  data->logger->notice(F("db Total number of record in DB to send"));       
  rc = db_exec("SELECT COUNT(*) FROM messages WHERE sent = 0");
  if (rc != SQLITE_OK) {
    data->logger->error(F("db select count to sent"));
    data->status->database=error;
  }

  /*
  // remove old DB
  bool obsolete;
  if (!db_obsolete(obsolete)) data->logger->error(F("db cheking obsolete DB"));

  if (obsolete){
    if (!db_remove()) data->logger->error(F("db remove obsoltete DB"));
  }
  */

  /*
  // migrate all old data from DB to archive
  bool obsolete;
  if (!db_obsolete(obsolete)) data->logger->error(F("db cheking obsolete DB"));
  while (obsolete){
    bool end;
    if (!data_purge()) data->logger->error(F("db purge DB"));
    if (!db_obsolete(obsolete)) data->logger->error(F("db cheking obsolete DB"));
  }
  */

  // migrate all old data from DB to archive
  data->logger->notice(F("db cheking obsolete DB"));
  bool obsolete;
  if (!db_obsolete(obsolete)) data->logger->error(F("db cheking obsolete DB"));
  if (obsolete){
    data->logger->notice(F("db flush data from obsolete DB to archive"));
    if (!data_purge(true)) data->logger->error(F("db purge DB"));
  }
  
  // if DB file is big and do not contain unsent messages
  // migrate all old data from DB to archive and regenerate DB
  // this is done because we cannot or is too slow execute VACUUM sql
  // here we lost the possibility to resent sent messages by recovery RPC in some cases
  File dbFile = SD.open("/stima.db", FILE_READ);
  uint32_t fsize=dbFile.size();
  dbFile.close();
  data->logger->notice(F("db db file size %l bytes"),fsize);
  if ( fsize > DB_FILESIZE_FOR_VACCUM){
    uint32_t number;
    int rc = db_count_delayed_messages(number);
    if (rc != SQLITE_OK) {
      data->logger->error(F("db count messages in db to sent"));
      data->status->database=error;
    } else {
      data->logger->notice(F("db messages in db to sent %l"),number);
      if (number == 0){
	data->logger->notice(F("db flush sent data from big DB to archive"));
	if (!data_purge(true)) data->logger->error(F("db purge DB"));
      }      
    }
  }

  dbFile = SD.open("/stima.db", FILE_READ);
  fsize=dbFile.size();
  dbFile.close();
  data->logger->notice(F("db db file size %l bytes"),fsize);
  if ( fsize > DB_FILESIZE_FOR_VACCUM){
    //                No memory for vacuum in esp32-c3
    //The VACUUM statement is used to reclaim storage by removing
    //obsolete data and reducing the size of the database file. It
    //does this by writing the full contents of all tables into a new
    //database file. This process frees all unused space and ensures
    //that all tables and indexes are stored contiguously.

    // very slow!  take more than 30 minutes!
    // the process is slow and we lost some messages in DB that we cannot insert in the mean time 
    # if portNUM_PROCESSORS > 1  
    uint8_t basePriority = GetPriority();
    SetPriority(TASK_BASE_PRIORITY);          // slow down task; this take a long time and we do not want to freeze everything 
    //if(db_exec("VACUUM INTO '/sd/newstima.db';") != SQLITE_OK) {
    if(db_exec("VACUUM;") != SQLITE_OK) {
      data->logger->error(F("db vacuum"));       
      data->status->database=error;
    }else{
      data->logger->notice(F("db end vacuum"));       
    }
    SetPriority(basePriority);
    # endif  
  }

  // last resource is migrate everythings to DB in any case
  // here we lost from publish unsent messages
  // here we lost the possibility to resend sent messages by recovery RPC in some cases  
  dbFile = SD.open("/stima.db", FILE_READ);
  fsize=dbFile.size();
  dbFile.close();
  data->logger->notice(F("db db file size %l bytes"),fsize);
  if ( fsize > (DB_FILESIZE_FOR_VACCUM+(DB_FILESIZE_FOR_VACCUM/2))){
    data->logger->notice(F("db flush any data from big DB to archive"));
    if (!data_purge(true)) data->logger->error(F("db purge DB"));
  }
  
  data->status->database=ok;
  sqlite_status=true;
  count_insert_retry=0;
  
  //  uint8_t basePriority = GetPriority();
  //  SetPriority(basePriority-1);
  //  SetPriority(basePriority);


  data->state = STATE_DB_QUEUE_START;
    
  for(;;){

    while (data->dbqueue->Peek(&message, pdMS_TO_TICKS( 1000 ))){ // peek one message
      if (message.sent==0 and message.topic[0] == NULL and message.payload[0] == NULL){ // if it is a SYNC recovery message
	status_data_recovery=false;                                   // the recovery transactio is ended
	data->dbqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));         // dequeue the message
	data->logger->notice(F("db recovery SYNC message dequeued"));
      }else{
	if (doDb(message)){
	  data->dbqueue->Dequeue(&message, pdMS_TO_TICKS( 0 ));       // all done: dequeue the message
	}else{
	  delay(3000);  // delay for the next retry; we can go in infinite loop if sdcard is ok and db is corrupted
	}
      //threadPublish.mqttDisconnect();
	if (!sqlite_status) sqlite_status = db_restart();         // try to restart SD card and sqlite
	if (!sqlite_status){
	  data->logger->notice(F("db SD do not restart; REBOOT"));
	  delay(5000);
	  ESP.restart();
	  //esp_system_abort("SD do not restart; REBOOT"); // return and terminate task if fatal error
        }
      }
    }
    
    // free memory
    //if(db_exec("PRAGMA shrink_memory;") != SQLITE_OK) {
    if(sqlite3_db_release_memory(db)) {
      data->logger->error(F("db release memory"));       
    }

    // check queue for rpc recovey
    if(data->rpcRecoveryqueue->Dequeue(&rpcrecovery, pdMS_TO_TICKS( 0 )))recovery();

    uint8_t basePriority = GetPriority();
    SetPriority(TASK_BASE_PRIORITY);          // slow down task; this take a long time and we do not want to freeze everything 
    while (db_recovery());                    // run one subquery (one time step) of the big recovery on DB
    while (archive_recovery());               // run until the recovery queue is full (less/equal then QUEUE_SPACELEFT_RECOVERY)
    SetPriority(basePriority);

    // we go in a critical state if MQTT publish do not work during a recovery RPC
    // the recovery queue go full and RPC do not end any more that is not a problem
    // but this stalls data purge and data recovery too
    if (getArchiveRecoveryState() == ARCHIVE_RECOVERY_NONE and
	getDbRecoveryState() == DB_RECOVERY_NONE) {
      // check semaphore for data recovey
      if(data->recoverysemaphore->Take(0)){
	if (!data_purge()) data->logger->error(F("db purge DB"));    // migrate old data to archive
	if (!status_data_recovery) run_data_recovery=true;           // enable recovery if transaction is not running
      }
      if(!data_recovery()) data->logger->error(F("db recovery DB")); // try to publish unsent messages      
    }

    data->logger->notice(F("db      db       queue space left %d"),data->dbqueue->NumSpacesLeft());   
    data->logger->notice(F("db      recovery queue space left %d"),data->recoveryqueue->NumSpacesLeft());   

    // checks for heap and stack
    //data->logger->notice(F("HEAP: %l"),esp_get_minimum_free_heap_size());
    if( esp_get_minimum_free_heap_size() < HEAP_MIN_WARNING){
      data->logger->error(F("free HEAP: %l"),esp_get_minimum_free_heap_size());
      data->status->no_heap_memory=error;
    }
    //data->logger->notice("stack db: %d",uxTaskGetStackHighWaterMark(NULL));
    if ( uxTaskGetStackHighWaterMark(NULL) < STACK_MIN_WARNING ){
      data->logger->error(F("db stack"));
      data->status->memory_collision=error;
    }
  }
};  
