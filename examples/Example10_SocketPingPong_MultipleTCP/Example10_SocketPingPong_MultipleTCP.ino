/*
 * @date 2026
 * @copyright Copyright (c) 2026, SparkFun Electronics Inc. This project is released under the MIT License.
 *
 * SPDX-License-Identifier: MIT
 *
 * Socket "Ping Pong" - TCP Data Transfers on multiple sockets
 * By: Paul Clark
 * SparkFun Electronics
 * Original version: December 30th 2021
 *
 * This example demonstrates how to transfer data from one Iridium 9604 to another using multiple TCP sockets.
 *
 * The Iridium 9604 uses the PDP context set by AT+UDCONF=19 (normally cid 1), which the network activates during
 * the LTE attach. The code checks it is active. (Example7_CheckPDPContext shows the details.)
 *
 * If you select "Ping":
 *   The code asks for the IP Address of the "Pong" Iridium 9604 - or the TCP echo server in `Utils`
 *   The code then opens multiple TCP sockets to the "Pong" Iridium 9604 using port number TCP_PORT_BASE, TCP_PORT_BASE + 1, etc.
 *   The code sends an initial "Ping" using Write Socket Data (+USOWR)
 *   The code polls continuously. When a +UUSORD URC message is received, data is read and passed to the socketReadCallback.
 *   When "Pong" is received by the callback, the code sends "Ping" in reply
 *   The Ping-Pong repeats 20 times
 *   The socket is closed after the 20th Ping is sent
 * If you select "Pong":
 *   The code opens multiple TCP sockets and waits for a connection and for data to arrive
 *   The code polls continuously. When a +UUSORD URC message is received, data is read and passed to the socketReadCallback.
 *   When "Ping" is received by the callback, the code sends "Pong" in reply
 *   The socket is closed after 120 seconds
 * Start the "Pong" first!
 *
 * Most mobile operators give the Iridium 9604 a private IP address, behind their network address translation (NAT).
 * Incoming TCP connections cannot reach it, so the "Pong" will usually not work. Instead, you can play ping-pong
 * with a computer running the TCP Echo Server from this library's Utils folder.
 * The server echoes back whatever it receives: the 9604 sends "Ping", gets "Ping" back and replies "Pong",
 * gets "Pong" back and replies "Ping", and so on.
 * Here's a quick how-to:
 *   Install Python 3 on your computer
 *   Copy Multi_TCP_Echo.py from the library Utils folder: https://github.com/sparkfun/SparkFun_Iridium_9604_Library/tree/main/Utils
 *   Find your computer's local IP address (usually 192.168.x.x. On Windows, run: ipconfig)
 *   Log in to your router and go to its Port Forwarding (or Virtual Server) settings:
 *     Create a new port forwarding rule
 *     The IP address is your computer's local IP address
 *     Set the internal and external ports to 1200-1204 (if you changed TCP_PORT_BASE or numConnections, change these to match)
 *     Set the protocol to TCP
 *     Enable the rule
 *   This opens a direct connection from the outside world, through your router, to ports 1200-1204 on your computer
 *     Remember to delete the rule again when you're done!
 *   Run the server: python Multi_TCP_Echo.py  (add --ports N if you changed numConnections)
 *     Allow Python through your computer's firewall if it asks
 *   Find your public IP address: search for "what is my IP address"
 *   Run this code and choose the "Ping" option
 *   Enter your public IP address when asked
 *   Sit back and watch the ping-pong!
 *   The code will stop after 20 Pings+Echos and 20 Pongs+Echos on each port
 *     On 5 ports, that's 400 TCP transfers in total!
 *
 * Feel like supporting open source hardware?
 * Buy a board from SparkFun!
 *
 * Hardware Connections:
 * Connect the Iridium 9604 to your board's hardware serial port (Serial1). Change moduleSerial if required
 * Open the serial monitor at 115200 baud to see the output
 */

#include <SparkFun_Iridium_9604.h> //Click here to get the library: http://librarymanager/All#SparkFun_Iridium_9604

// Connect to the Iridium 9604 using hardware Serial1
#if defined(ARDUINO_ARCH_STM32) && !defined(HAVE_HWSERIAL1)
  // STM32duino only creates the generic 'Serial' by default. Create a serial port on USART1 (default pins for your board)
  #if defined(STM32_CORE_VERSION_MAJOR) && (STM32_CORE_VERSION_MAJOR >= 3)
    Uart moduleSerialPort(USART1);           // STM32duino v3: Uart
  #else
    HardwareSerial moduleSerialPort(USART1); // STM32duino v2: HardwareSerial
  #endif
  #define moduleSerial moduleSerialPort
#else
  #define moduleSerial Serial1
#endif

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// Usually we would tell the library which GPIO pin to use to control the Iridium 9604 power (see below),
// but we can start the Iridium 9604 without a power pin. It just means we need to manually 
// turn the power on if required! ;-D
SFE_IRIDIUM_9604 myModule;

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// We need to tell the library what GPIO pin is connected to the Iridium 9604 power pin.
// If you're using the MicroMod Asset Tracker and the MicroMod Artemis Processor Board,
// the pin name is G2 which is connected to pin AD34.
// Change the pin number if required.
//SFE_IRIDIUM_9604 myModule(34);

// Create a SFE_IRIDIUM_9604 object to use throughout the sketch
// If you are using the LTE GNSS Breakout, and have access to the Iridium 9604's RESET_N pin, you can pass that to the library too
// allowing it to do an emergency shutdown if required.
// Change the pin numbers if required.
//SFE_IRIDIUM_9604 myModule(34, 35); // PWR_ON, RESET_N

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

const int numConnections = 5; // How many sockets do you want to use? Max is 7.
unsigned int TCP_PORT_BASE = 1200; // Change this if required

bool iAmPing;

// Keep track of how many ping-pong exchanges have taken place. "Ping" closes the socket when pingCount reaches pingPongLimit.
volatile int pingCount[numConnections];
volatile int pongCount[numConnections];
const int pingPongLimit = 20;

// Keep track of how long the socket has been open. "Pong" closes the socket when timeLimit (millis) is reached.
unsigned long startTime;
const unsigned long timeLimit = 120000; // 120 seconds

#include <IPAddress.h> // Needed for sockets
volatile int socketNum[numConnections]; // Record the socket numbers. -1 indicates the socket is invalid or closed.
// Record which connections have finished. (The socket numbers are kept, so late data on a finished connection is recognised.)
volatile bool finished[numConnections];

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// processSocketListen is provided to the Iridium 9604 library via a 
// callback setter -- setSocketListenCallback. (See setup())
void processSocketListen(int listeningSocket, IPAddress localIP, unsigned int listeningPort, int socket, IPAddress remoteIP, unsigned int port)
{
  Serial.println();
  Serial.print(F("Socket connection made: listeningSocket "));
  Serial.print(listeningSocket);
  Serial.print(F(" localIP "));
  Serial.print(localIP[0]);
  Serial.print(F("."));
  Serial.print(localIP[1]);
  Serial.print(F("."));
  Serial.print(localIP[2]);
  Serial.print(F("."));
  Serial.print(localIP[3]);
  Serial.print(F(" listeningPort "));
  Serial.print(listeningPort);
  Serial.print(F(" socket "));
  Serial.print(socket);
  Serial.print(F(" remoteIP "));
  Serial.print(remoteIP[0]);
  Serial.print(F("."));
  Serial.print(remoteIP[1]);
  Serial.print(F("."));
  Serial.print(remoteIP[2]);
  Serial.print(F("."));
  Serial.print(remoteIP[3]);
  Serial.print(F(" port "));
  Serial.println(port);
}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// processSocketData is provided to the Iridium 9604 library via a 
// callback setter -- setSocketReadCallback. (See setup())
void processSocketData(int socket, String theData)
{
  int connection = -1;
  for (int i = 0; i < numConnections; i++)
    if (socketNum[i] == socket)
      connection = i;

  if (connection == -1)
  {
    Serial.println();
    Serial.print(F("Data received on unexpected socket "));
    Serial.println(socket);
    return;
  }
  
  Serial.println();
  Serial.print(F("Data received on socket "));
  Serial.print(socket);
  Serial.print(F(" : "));
  Serial.println(theData);
  
  if (theData == String("Ping")) // Look for the "Ping"
  {
    if (pongCount[connection] < pingPongLimit)
    {
      const char pong[] = "Pong";
      myModule.socketWrite(socket, pong); // Send the "Pong"
      pongCount[connection] = pongCount[connection] + 1; // ++ on a volatile is deprecated in C++20
    }
  }

  if (theData == String("Pong")) // Look for the "Pong"
  {
    if (pingCount[connection] < pingPongLimit)
    {
      const char ping[] = "Ping";
      myModule.socketWrite(socket, ping); // Send the "Ping"
      pingCount[connection] = pingCount[connection] + 1; // ++ on a volatile is deprecated in C++20
    }
  }

  Serial.print(F("pingCount = "));
  Serial.print(pingCount[connection]);
  Serial.print(F(" : pongCount = "));
  Serial.println(pongCount[connection]);
}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// processSocketClose is provided to the Iridium 9604 library via a 
// callback setter -- setSocketCloseCallback. (See setup())
// 
// Note: the Iridium 9604 only sends a +UUSOCL URC when the socket os closed by the remote
void processSocketClose(int socket)
{
  Serial.println();
  Serial.print(F("Socket "));
  Serial.print(socket);
  Serial.println(F(" closed!"));
}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

void setup()
{
  for (int i = 0; i < numConnections; i++) // Reset the ping and pong counts
  {
    pingCount[i] = 0;
    pongCount[i] = 0;
  }

  String currentOperator = "";

  Serial.begin(115200); // Start the serial console

  // On ESP32, if you need non-default serial pins, uncomment and adapt the next three lines:
  //int rxPin = 16;
  //int txPin = 17;
  //moduleSerial.begin(115200, SERIAL_8N1, rxPin, txPin);

  // Wait for user to press key to begin
  Serial.println(F("Iridium 9604 Example"));
  Serial.println(F("Press any key to begin"));
  
  while (!Serial.available()) // Wait for the user to press a key (send any serial character)
    ;
  while (Serial.available()) // Empty the serial RX buffer
    Serial.read();

  //myModule.enableDebugging(); // Uncomment this line to enable helpful debug messages on Serial

  // For the MicroMod Asset Tracker (SARA-R5), we needed to invert the power pin so it pulls high instead of low
  // Uncomment the next line if your board needs it
  //myModule.invertPowerPin(true); 

  // Initialize the Iridium 9604
  if (myModule.begin(moduleSerial, 115200) )
  {
    Serial.println(F("Iridium 9604 connected!"));
  }
  else
  {
    Serial.println(F("Unable to communicate with the Iridium 9604."));
    Serial.println(F("Manually power-on the Iridium 9604 and try again."));
    while (1) ; // Loop forever on fail
  }

  // The Iridium 9604 supports LTE-M cellular and Iridium satellite - but only one at a time.
  // This example needs LTE Cat M1. setRAT does nothing if LTE Cat M1 is already selected.
  // (If the RAT does need to be changed, setRAT reboots the module - which takes a few seconds.)
  if (myModule.setRAT(IRIDIUM_9604_RAT_LTE_CAT_M1) != IRIDIUM_9604_SUCCESS)
  {
    Serial.println(F("Unable to select the LTE Cat M1 radio access technology! Freezing..."));
    while (1)
      ; // Do nothing more
  }
  Serial.println();

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  // First check to see if we're connected to an operator:
  if (myModule.getOperator(&currentOperator) == IRIDIUM_9604_SUCCESS)
  {
    Serial.print(F("Connected to: "));
    Serial.println(currentOperator);
  }
  else
  {
    Serial.print(F("The Iridium 9604 is not yet connected to an operator. Please use the previous examples to connect. Or wait and retry. Freezing..."));
    while (1)
      ; // Do nothing more
  }

  // The Iridium 9604 does not support the SARA-R5's AT+UPSD / AT+UPSDA data profiles. Its internal TCP/IP stack uses
  // the PDP (Packet Data Protocol) context set by AT+UDCONF=19 (cid 1 - the default EPS bearer), which the network
  // activates during the LTE attach. Check that PDP context is active - and activate it if it is not
  int pdpCid = 1;
  if (myModule.getDefaultPDPcontext(&pdpCid) != IRIDIUM_9604_SUCCESS)
    Serial.println(F("Warning: getDefaultPDPcontext failed. Assuming PDP context 1"));
  bool pdpActive = false;
  if ((myModule.getPDPcontextState(pdpCid, &pdpActive) != IRIDIUM_9604_SUCCESS) || !pdpActive)
  {
    Serial.print(F("Activating PDP context "));
    Serial.println(pdpCid);
    if (myModule.activatePDPcontext(true, pdpCid) != IRIDIUM_9604_SUCCESS)
    {
      Serial.println(F("activatePDPcontext failed! Freezing..."));
      while (1)
        ; // Do nothing more
    }
  }

  //Print the dynamic IP Address (of the PDP context)
  IPAddress myAddress;
  myModule.getPDPaddress(pdpCid, &myAddress);
  Serial.print(F("\r\nMy IP Address is: "));
  Serial.print(myAddress[0]);
  Serial.print(F("."));
  Serial.print(myAddress[1]);
  Serial.print(F("."));
  Serial.print(myAddress[2]);
  Serial.print(F("."));
  Serial.println(myAddress[3]);

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  // Set a callback to process the socket listen
  myModule.setSocketListenCallback(&processSocketListen);
  
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  // Set a callback to process the socket data
  myModule.setSocketReadCallback(&processSocketData);
  
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  // Set a callback to process the socket close
  // 
  // Note: the Iridium 9604 only sends a +UUSOCL URC when the socket os closed by the remote
  myModule.setSocketCloseCallback(&processSocketClose);
  
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  Serial.println(F("\r\nDo you want to Ping or Pong? (Always start the Pong first!)\r\n"));
  Serial.println(F("1: Ping"));
  Serial.println(F("2: Pong"));
  Serial.println(F("\r\nPlease enter the number (followed by CR / Carriage Return): "));
  
  char c = 0;
  bool selected = false;
  int selection = 0;
  while (!selected)
  {
    while (!Serial.available()) ; // Wait for a character to arrive
    c = Serial.read(); // Read it
    if (c == '\r')
      Serial.println(); // Echo the CR as a new line
    else if (c >= ' ')
      Serial.write(c); // Echo the character, so you can see what you typed
    if (c == '\r') // Is it a CR?
    {
      if ((selection >= 1) && (selection <= 2))
      {
        selected = true;
        if (selection == 1)
        {
          Serial.println(F("\r\nPing selected!"));
          Serial.print(F("The Ping will send ~"));
          Serial.print(pingPongLimit);
          Serial.print(F(" Pings on each of the "));
          Serial.print(numConnections);
          Serial.println(F(" sockets, then end the test."));
          Serial.println(F("(The sockets are left open. The remote end closes them when it times out.)"));
        }
        else
        {
          Serial.println(F("\r\nPong selected!"));
          Serial.print(F("The Pong will reply to Pings for "));
          Serial.print(timeLimit / 1000);
          Serial.println(F(" seconds, then close the sockets and end the test."));
        }
      }
      else
      {
        Serial.println(F("Invalid choice. Please try again:"));
        selection = 0;
      }
    }
    else if ((c >= '0') && (c <= '9'))
    {
      selection = c - '0'; // Store a single digit
    }
  }

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  if (selection == 1) // Ping
  {
    iAmPing = true;
    
    Serial.println(F("\r\nPlease enter the IP number you want to ping (nnn.nnn.nnn.nnn followed by CR / Carriage Return): "));

    char c = 0;
    bool selected = false;
    int val = 0;
    IPAddress theAddress = {0,0,0,0};
    int field = 0;
    while (!selected)
    {
      while (!Serial.available()) ; // Wait for a character to arrive
      c = Serial.read(); // Read it
      if (c == '\r')
        Serial.println(); // Echo the CR as a new line
      else if (c >= ' ')
        Serial.write(c); // Echo the character, so you can see what you typed
      if (c == '\r') // Is it a CR?
      {
        theAddress[field] = val; // Store the current value
        if (field == 3)
          selected = true;
        else
        {
          Serial.println(F("Invalid IP Address. Please try again:"));
          val = 0;
          field = 0;
        }
      }
      else if (c == '.') // Is it a separator
      {
        theAddress[field] = val; // Store the current value
        if (field <= 2)
          field++; // Increment the field
        val = 0; // Reset the value
      }
      else if ((c >= '0') && (c <= '9'))
      {
        val *= 10; // Multiply by 10
        val += c - '0'; // Add the digit
      }
    }

    Serial.print(F("Remote address is "));
    Serial.print(theAddress[0]);
    Serial.print(F("."));
    Serial.print(theAddress[1]);
    Serial.print(F("."));
    Serial.print(theAddress[2]);
    Serial.print(F("."));
    Serial.println(theAddress[3]);
    
    // Open the sockets
    for (int i = 0; i < numConnections; i++)
    {
  
      socketNum[i] = myModule.socketOpen(IRIDIUM_9604_TCP);
      if (socketNum[i] == -1)
      {
        Serial.println(F("socketOpen failed! Freezing..."));
        while (1)
          myModule.bufferedPoll(); // Do nothing more except process any received data
      }
  
      Serial.print(F("Connection "));
      Serial.print(i);
      Serial.print(F(" is using socket "));
      Serial.println(socketNum[i]);

      // Connect to the remote IP Address
      if (myModule.socketConnect(socketNum[i], theAddress, TCP_PORT_BASE + i) != IRIDIUM_9604_SUCCESS)
      {
        Serial.println(F("socketConnect failed! Freezing..."));
        while (1)
          myModule.bufferedPoll(); // Do nothing more except process any received data
      }
      else
      {
        Serial.println(F("Socket connected!"));
      }
  
      // Send the first ping to start the ping-pong
      const char ping[] = "Ping";
      myModule.socketWrite(socketNum[i], ping); // Send the "Ping"
    }
        
  }

    
// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  else // if (selection == 2) // Pong
  {
    iAmPing = false;
    
    // Open the sockets
    for (int i = 0; i < numConnections; i++)
    {
      socketNum[i] = myModule.socketOpen(IRIDIUM_9604_TCP);
      if (socketNum[i] == -1)
      {
        Serial.println(F("socketOpen failed! Freezing..."));
        while (1)
          myModule.bufferedPoll(); // Do nothing more except process any received data
      }
  
      Serial.print(F("Connection "));
      Serial.print(i);
      Serial.print(F(" is using socket "));
      Serial.println(socketNum[i]);

      // Start listening for a connection
      if (myModule.socketListen(socketNum[i], TCP_PORT_BASE + i) != IRIDIUM_9604_SUCCESS)
      {
        Serial.println(F("socketListen failed! Freezing..."));
        while (1)
          myModule.bufferedPoll(); // Do nothing more except process any received data
      }
    }
  }

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

  startTime = millis(); // Record that start time

}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

void loop()
{
  myModule.bufferedPoll(); // Process the backlog (if any) and any fresh serial data

  for (int i = 0; i < numConnections; i++)
  {
    if (iAmPing) // Ping - close the socket when we've reached pingPongLimit
    {
      if ((pingCount[i] >= pingPongLimit) && (!finished[i]))
      {
        printSocketParameters(socketNum[i]);
        
        //Uncomment the next line to close the sockets here, instead of letting the remote end close them when they time out
        //myModule.socketClose(socketNum[i]); // Close the socket
        
        finished[i] = true;
      }
    }
    
    else // Pong - close the socket when we've reached the timeLimit
    {
      if ((millis() > (startTime + timeLimit)) && (!finished[i]))
      {
        if (socketNum[i] >= 0)
        {
          printSocketParameters(socketNum[i]);
          myModule.socketClose(socketNum[i]); // Close the socket
          socketNum[i] = -1;
        }
        finished[i] = true;
      }
    }
  }

  // Print a message when all the sockets are finished
  static bool testComplete = false;
  if (!testComplete)
  {
    bool allFinished = true;
    for (int i = 0; i < numConnections; i++)
      if (!finished[i])
        allFinished = false;
    if (allFinished)
    {
      Serial.println(F("\r\nTest complete!"));
      testComplete = true;
    }
  }
}

// =-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// Print the socket parameters
// Note: the socket must be open. ERRORs will be returned if the socket is closed.
void printSocketParameters(int socket)
{
  // Each value is read before its label is printed, so any debug messages do not appear in the middle of the line
  Serial.print(F("\r\nSocket parameters for socket: "));
  Serial.println(socket);
  
  IRIDIUM_9604_socket_protocol_t socketType;
  myModule.querySocketType(socket, &socketType);
  Serial.print(F("Socket type: "));
  if (socketType == IRIDIUM_9604_TCP)
    Serial.println(F("TCP"));
  else if (socketType == IRIDIUM_9604_UDP)
    Serial.println(F("UDP"));
  else
    Serial.println(F("UNKNOWN! (Error!)"));
  
  int lastError;
  myModule.querySocketLastError(socket, &lastError);
  Serial.print(F("Last error: "));
  Serial.println(lastError);
  
  uint32_t bytesSent;
  myModule.querySocketTotalBytesSent(socket, &bytesSent);
  Serial.print(F("Total bytes sent: "));
  Serial.println(bytesSent);
  
  uint32_t bytesReceived;
  myModule.querySocketTotalBytesReceived(socket, &bytesReceived);
  Serial.print(F("Total bytes received: "));
  Serial.println(bytesReceived);
  
  IPAddress remoteAddress;
  int remotePort;
  myModule.querySocketRemoteIPAddress(socket, &remoteAddress, &remotePort);
  Serial.print(F("Remote IP Address: "));
  Serial.print(remoteAddress[0]);
  Serial.print(F("."));
  Serial.print(remoteAddress[1]);
  Serial.print(F("."));
  Serial.print(remoteAddress[2]);
  Serial.print(F("."));
  Serial.println(remoteAddress[3]);

  IRIDIUM_9604_tcp_socket_status_t socketStatus;
  myModule.querySocketStatusTCP(socket, &socketStatus);
  Serial.print(F("Socket status (TCP sockets only): "));
  if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_INACTIVE)
    Serial.println(F("INACTIVE"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_LISTEN)
    Serial.println(F("LISTEN"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_SYN_SENT)
    Serial.println(F("SYN_SENT"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_SYN_RCVD)
    Serial.println(F("SYN_RCVD"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_ESTABLISHED)
    Serial.println(F("ESTABLISHED"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_FIN_WAIT_1)
    Serial.println(F("FIN_WAIT_1"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_FIN_WAIT_2)
    Serial.println(F("FIN_WAIT_2"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_CLOSE_WAIT)
    Serial.println(F("CLOSE_WAIT"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_CLOSING)
    Serial.println(F("CLOSING"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_LAST_ACK)
    Serial.println(F("LAST_ACK"));
  else if (socketStatus == IRIDIUM_9604_TCP_SOCKET_STATUS_TIME_WAIT)
    Serial.println(F("TIME_WAIT"));
  else
    Serial.println(F("UNKNOWN! (Error!)"));
      
  uint32_t bytesUnack;
  myModule.querySocketOutUnackData(socket, &bytesUnack);
  Serial.print(F("Unacknowledged outgoing bytes: "));
  Serial.println(bytesUnack);
}
