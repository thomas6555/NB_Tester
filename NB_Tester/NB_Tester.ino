#include <LiquidCrystal_PCF8574.h>
#include <Wire.h>
LiquidCrystal_PCF8574 lcd(0x27); 

#include <SoftwareSerial.h>    
SoftwareSerial mySerial(9, 8); 
#define TX 8      
#define RX 9   
#define EMERGOFF 2 
#define IGT 3
#define GSM_EN 4    
//Char data = ""; // 儲存來自BC26回覆的字串參數    
String data="" ; //   
String data_on="" ; // 擷取部分字串參數的儲存參數    
int sta = 1; // 迴圈的status參數判斷                  
int time_count = 0;                                   
int count = 0; // 副程式中來自BC26的回覆次數計數器    
int band = 8; // 設定頻段(B8)    
int IP_count1 = 0;               
void(* resetFunc) (void) = 0; // 宣告系統重置參數   
int reset_count = 0; // 系統重新啟動計時器宣告      
String AK = "cJfV9BJID87ldXZk"; // 平台的AK金鑰參數     
String DID = "7255458640135639"; // 平台的裝置ID參數    
String SID = "TEMP"; // 平台的感測器ID參數              
String data_tcp_build = "AT+QSOC=1,1,1"; // 建立TCP通訊的AT指令  
String tcpserver_connect = "AT+QSOCON=0,7789,\"150.117.122.166\"";   
String noreply = "no reply, reset all";                              


void setup()
{
  lcd.begin(16, 2); // initialize the lcd  
  Serial.begin(115200); 
  mySerial.begin(115200); 
  Serial.println("setup()"); //degug 
  pinInitial(); 
   
   lcd.setBacklight(255);
    lcd.home();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Ublox NB Module!");
  
    delay(200);
    BC26_initail(); 
    delay(2000); 
  
} 



void loop()
{   
Serial.println("loop()");  //degug 
if(reset_count >= 3600)
   { // 30min後系統重開          
     resetFunc();                                         
   }                                                    
if(time_count >= 60)
   {                                                                      
     data_update(AK, DID, SID, String(reset_count));      
     time_count = 0;                                      
   }                                                    
                                        
delay(1000);                                          
time_count++;                                        
reset_count++; // 系統重新啟動計時器累加                 
    
} 

void build_TCP_connect(){ // 建立TCP連線通道
Serial.println("build_TCP_connect");   //degug  
mySerial.println(data_tcp_build);
}


void connect_toserver(){ // 與伺服器連接
Serial.println("connect_toserver");    //degug 
mySerial.println(tcpserver_connect);
}


void reading(int sta_pre, int sta)
{ 
   Serial.println("reading");   //degug 
   while(sta_pre == sta)
        { // 等待模組訊息回覆 
         serial_read(); 
         delay(1*1000); 
         break; 
         count++; 
        } 
   if(count > 10)
     { // 超過10秒未有回覆，
       count = 0;
       Serial.println("no replay, send next data after 2 seconds");
       delay(1*1000);
       sta_pre++;
     }
   count = 0;
   sta_pre = sta;
}


String api_string(String AK, String DID, String SID, String data)
{ String api_pass = "{\"a\":\""; 
  api_pass.concat(AK); 
  api_pass.concat("\",\"d\":\""); 
  api_pass.concat(DID); 
  api_pass.concat("\",\"s\":\""); 
  api_pass.concat(SID); 
  api_pass.concat("\",\"v\":\""); 
  api_pass.concat(data); 
  api_pass.concat("\"}"); 
  Serial.print("api_pass: "); 
  Serial.println(api_pass); 
  return api_pass; 
} 


String str2hex(String str)
{ // API字串轉hex格式function
 Serial.println("str2hex");   //degug 
String hex_string = "";
for(int i = 0; i < str.length(); i++)
   { hex_string += String(str[i], HEX); 
   } 
return hex_string; 

} 



void data_update(String AK, String DID, String SID, String data)
{ // 資料上傳function
     Serial.println("data_update");   //degug 
   //  Serial.println("Sending data......");
     lcd.setCursor(0, 1);
     lcd.print("Sending data......");   
     int sta_pre = sta;
     build_TCP_connect(); // "AT+QSOC=1,1,1"; // 建立TCP通訊的AT指令
     reading(sta_pre, sta);

     connect_toserver();  // "AT+QSOCON=0,7789,\"150.117.122.166\""
     reading(sta_pre, sta);

      mySerial.print("AT+QSOSEND=0,"+String(api_string(AK, DID, SID, data).length()+2)+",");
      mySerial.println(str2hex(api_string(AK, DID, SID, data))+"0d0a");
      reading(sta_pre, sta);

      mySerial.println("AT+QSODIS=0");
      reading(sta_pre, sta);

      mySerial.println("AT+QSOCL=0");
      reading(sta_pre, sta);
}





void pinInitial(){    
Serial.println("pinInitial");  //degug          
pinMode(TX, OUTPUT);       
pinMode(RX, INPUT);     
pinMode(EMERGOFF, OUTPUT);     
pinMode(IGT, OUTPUT);  
pinMode(GSM_EN, OUTPUT);  
 
digitalWrite(EMERGOFF, LOW);     
digitalWrite(IGT, LOW);   
digitalWrite(GSM_EN, LOW);    
}                           

void BC26_initail()
{  
Serial.println("SARA-R410M_INIT");  //degug    
digitalWrite(EMERGOFF, HIGH);
digitalWrite(GSM_EN, HIGH); 
delay(3000);
digitalWrite(IGT, HIGH); 
delay(1000);
digitalWrite(IGT, LOW);
delay(8000);                
BC26_reset();                      
delay(1*1000);                     
set_cereg();  //"AT+CEREG=2"                  
delay(5*1000);
query_cereg(); //"AT+CEREG?"
delay(2*1000);
query_preRSRP();
delay(2*1000);
query_RSRP();
delay(5*1000);
while(1)      
{  
sta = 4; 
query_preRSRP();
delay(2*1000);            
query_RSRP(); 
delay(5*1000);
}             


//ask_for_IP(); // 查詢IP狀況        
//delay(5*1000);                     
}    

void BC26_reset()
{                                                            
// reset BC26  
   Serial.println("ATE0");  //degug
   mySerial.println("ATE0");
  // delay(1*1000); 
   while (sta == 1) 
   {
     serial_read();  //sat=1                                         
     delay(1*1000);                                           
     count++;                                                 
     if (count > 10) 
        { // 超過10秒未有回覆，重新啟動系統        
             count = 0;                                
           //  Serial.println(noreply); 
             lcd.setCursor(0, 1);
             lcd.print("Noreply!");                 
             resetFunc();                              
        }                                         
    }                                                        
    count = 0;                                                
}                                                        

void set_cereg()  //AT+CEREG=2
{
 
     while (sta == 2) 
        { 
        Serial.println("AT+CEREG=2");  //degug
        mySerial.println("AT+CEREG=2");
        serial_read(); //sat=2
        delay(1*1000);
        count++;
        if (count > 10) 
           { // 超過10秒未有回覆，重新啟動系統
              count = 0;
              lcd.setCursor(0, 1);
              lcd.print("Noreply!");  
           //   resetFunc();
           }
        }
count = 0;
}



void query_cereg()  //AT+CEREG?
{
while (sta == 3) 
      { // 等待模組訊息回覆
        Serial.println("AT+CEREG?");  //degug
        mySerial.println("AT+CEREG?");
        
        serial_read(); //sat=3
        delay(2*1000);
        count++;
        if (count > 60) 
           { // 超過10秒未有回覆，重新啟動系統
              count = 0;
              lcd.setCursor(0, 1);
              lcd.print("Noreply!");  
              resetFunc();
           }
      }
count = 0;
}


void query_preRSRP()  //AT+UCGED=5
{
while (sta == 4) 
      {
        Serial.println("AT+UCGED=5");  //degug
        mySerial.println("AT+UCGED=5");
        serial_read(); //sat=5
        delay(1*1000);
        count++;
        if (count > 10) 
           { // 超過10秒未有回覆，重新啟動系統
              count = 0;
              lcd.setCursor(0, 1);
              lcd.print("Noreply!");  
              resetFunc();
           }
      }
count = 0;
}

void query_RSRP()  //AT+UCGED?
{
while (sta == 5) 
      { 
        Serial.println("AAT+UCGED?");  //degug
        mySerial.println("AT+UCGED?");
        serial_read(); //sat=3
        delay(2*1000);
        count++;
        if (count > 100) 
           { // 超過10秒未有回覆，重新啟動系統
              count = 0;
              lcd.setCursor(0, 1);
              lcd.print("Noreply!");  
              resetFunc();
           }
      }
count = 0;
}







void ask_for_IP()
{ // 查詢IP狀況
Serial.println("ask_for_IP");   //degug 
mySerial.println("AT+CGDCONT?");
while (sta == 3) 
{ // 等待模組訊息回覆
   serial_read();
   delay(1*1000);
   count++;
   if (count > 10) 
   { // 每10秒問一次IP狀況
      IP_count1++;
      mySerial.println("AT+CGDCONT?");
      count = 0;
      if(IP_count1 > 6)
         { // 一分鐘後仍沒找到IP，重新開機
             
              lcd.setCursor(0, 1);
              lcd.print("Noreply!");  
             resetFunc();
         }
    }
}
count = 0;
IP_count1 = 0;
}



void serial_read()
{
   //  Serial.println("serial_read()");  //degug

      while (mySerial.available() == 0) //
             {                                                   
               delay(1);                                       
             }                                                   
      String response = "";                               
                                                     
      while (mySerial.available()) //
            {                                                   
            delay(2);                                       
            response += char(mySerial.read()); //
            }

        Serial.println(response); 



         char Buf[65];
         response.toCharArray(Buf, 65);
         char *pch;
         char *pch1;
       // char pch[]="";
 

       if (response.length() > 0) 
        {         
         // data.trim();
          if(sta == 1)
            {
             count++;
            }
          if(sta == 1)
            {
             if(count >= 1)
               {
                   lcd.setCursor(0, 0);
                   lcd.print("Power on module");  
                   sta++;
                   count = 0;
               }
            }
          else if(sta == 2)
               {
                  pch = strstr(Buf, "OK");                 
                  if (pch != NULL)           
                   {
                     sta++;
                     Serial.println("AT+CEREG=2 --> OK");  //degug 
                     Serial.println(pch);  //degug
                     lcd.clear();
                     lcd.setCursor(0, 0);
                     lcd.print("AT+CEREG=2->OK");
                   }
               }
          else if(sta == 3)   //AT+CEREG? 
               {
                      Serial.println("AT+CEREG?");  //degug
                       pch = strstr(Buf, "2,1");    
                  if (pch != NULL) 
                   {
                     sta++;
                     Serial.println("AT+CEREG --> OK");  //degug 
                     Serial.println(pch);  //degug  
                      lcd.clear();
                      lcd.setCursor(0, 0);
                      lcd.print("AT+CEREG->OK");
                   }
               }
          else if(sta == 4)   //AT+UCGED=5
                   {
                      Serial.println("AT+UCGED=5");  //degug
                       pch = strstr(Buf, "OK");                
                      if (pch != NULL)
                       {
                         sta++;
                         Serial.println("AT+UCGED=5 --> OK");  //degug
                         Serial.println(pch);  //degug  
                          lcd.clear();
                          lcd.setCursor(0, 0);
                          lcd.print("Pre_RSRP->OK");
                       }
                   }

          else if(sta == 5)   //AT+UCGED?
                   {
                      Serial.println("AT+UCGED?");  //degug

                       pch = strstr(Buf, "-");    
                       pch1 = strstr(Buf, "RSRQ: "); 
                      if (pch != NULL)

                       {
                         sta++;
                         Serial.println("RSRP->OK");  //degug
                         Serial.println(pch);  //degug  
                          lcd.clear();
                          lcd.setCursor(0, 0);
                          lcd.print("RSRP:");
                          pch[7]=0;
                          lcd.setCursor(7, 0);
                          lcd.print(pch);
                          
                        //  pch1[14]=0;
                          lcd.setCursor(0, 1);
                          lcd.print(pch1+9);
                          lcd.setCursor(0, 1);
                          lcd.print("RSRQ:  ");
                          lcd.setCursor(14, 1);
                          lcd.print("   ");
                       }
                   }



       /*     else if(sta == 5)
                   {    if(data == "OK")
                          { // 連線至伺服器 
                            sta++; 
                          } 

                   }    */
          else if(sta > 5)
                   { // 傳輸資料與伺服器端訊息回傳
                     // +QSONMI
                //     for(int i = 0; i < 8; i++)
                //        { data_on += data[i]; 
                //        } 
                //     if(data_on == "+QSONMI=" || data_on == "AT+QSOSE")
                        { sta++; 
                        }
                   //  else if(data[0] == O && data[1] == K )
                   //     { sta++; 
                   //     } 
                    } 
        } 
       // data = "";
       // data_on = "";
} 
