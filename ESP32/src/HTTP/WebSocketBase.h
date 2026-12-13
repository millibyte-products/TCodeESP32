#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "WebSocketJson.h"
// #include "LogHandler.h"
#include "BatteryHandler.h"
#include "TCodeInterface.h"

class WebSocketBase : public TCodeInterface {
    public:
    void init() 
    {
        isBaseInitialized = true;
    }

    virtual void sendCommand(const char* command, size_t commandLen, const char* message = 0, size_t messageLen = MAX_WS_MESSAGE) = 0;
    virtual void closeAll() = 0;
    virtual void sendLogTask(void *webSocketHandler) = 0;

    size_t available() override
    {
        return m_TCodeQueue && uxQueueMessagesWaiting(m_TCodeQueue);
    }

    size_t read(char* buf)  override
    {
        if(!m_TCodeQueue || m_TCodeQueue == NULL)
        {
            if(millis() >= lastMessage + messageLimit) {
                lastMessage = millis();
                LogHandler::error(_TAG, "Websocket TCode queue was null");
            }
            return 0;
        } 
        if(!xQueueReceive(m_TCodeQueue, buf, 0)) 
        {
            buf[0] = {0};
            return 0;
        }
        //tcode->toCharArray(webSocketData, tcode->length() + 1);
        // Serial.print("Top tcode: ");
        // Serial.println(webSocketData);
        return strnlen(buf, MAX_COMMAND);
    }

    void sendRawLog(const char* message, size_t len = MAX_WS_MESSAGE) 
    {
        sendCommand("log", 4, message, len);
    }
    void sendLog(LogLevel level, const char* message, size_t len = MAX_WS_MESSAGE) {

		switch (level) 
        {
            case LogLevel::NONE:
                sendRawLog(message, len);
                break;
            case LogLevel::INFO:
                sendCommand("info", 5, message, len);
                break;
            case LogLevel::WARNING:
                sendCommand("warn", 5, message, len);
                break;
            case LogLevel::ERROR:
                sendCommand("error", 6, message, len);
                break;
            case LogLevel::VERBOSE:
                sendCommand("verbose", 8, message, len);
                break;
            case LogLevel::DEBUG:
                sendCommand("debug", 6, message, len);
                break;
            default:
                break;
		}
    }

    static void startLoggingTask(void *taskStartParameters)
    {
        ((WebSocketBase*)taskStartParameters)->sendLogTask(taskStartParameters);
    }
    static void stopLoggingTask(void *taskStartParameters)
    {
        ((WebSocketBase*)taskStartParameters)->sendLogTaskRunning = false;
    }

protected:
    QueueHandle_t m_TCodeQueue;
    SemaphoreHandle_t m_xMutex;
    bool sendLogTaskRunning = false;
    static const int COMMAND_PADDING = 100;

    // Writes the JSON envelope for command/message into buf (bufSize bytes,
    // see WebSocketJson::commandBufferSize). Lengths are upper bounds: text
    // stops at the first NUL, so callers that count the terminator are fine.
    // Returns 0 if over the protocol limits or the result does not fit.
    size_t compileCommand(char* buf, size_t bufSize, const char* command, size_t commandLen, const char* message = 0, size_t messageLen = 0) {
        const size_t cmdLen = command ? strnlen(command, commandLen) : 0;
        if(cmdLen > MAX_WS_COMMAND)
        {
            Serial.printf("[WebSocketBase] compileCommand: ERROR Sending WS commands: %.*s, \nCommand len (%u) it too long! MAX(%i)\n", (int)cmdLen, command, (unsigned)cmdLen, MAX_WS_COMMAND);
            return 0;
        }
        const size_t msgLen = message ? strnlen(message, messageLen) : 0;
        if(message && msgLen > MAX_WS_MESSAGE)
        {
            Serial.printf("[WebSocketBase] compileCommand: ERROR Sending WS commands: %.*s,\nMessage len (%u) it too long! MAX(%i)\n", (int)cmdLen, command, (unsigned)msgLen, MAX_WS_MESSAGE);
            return 0;
        }
        // +1 so the comparison includes the terminator (exact match, not prefix).
        if(LogHandler::getLogLevel() > LogLevel::DEBUG && !isLogCommand(command, cmdLen + 1))
        {
            if(message)
                Serial.printf("[WebSocketBase] compileCommand: Sending WS commands: %.*s, Message: %.*s\n", (int)cmdLen, command, (int)msgLen, message);
            else
                Serial.printf("[WebSocketBase] compileCommand: Sending WS commands: %.*s\n", (int)cmdLen, command);
        }
        return WebSocketJson::compileCommand(buf, bufSize, command, cmdLen, message, msgLen);
    }

    void processWebSocketTextMessage(const char* msg) 
    {
        if(strpbrk(msg, "{") == nullptr)  
        {
            if(!m_TCodeQueue || m_TCodeQueue == NULL)
            {
                LogHandler::error(_TAG, "TCode queue was null");
            } 
            else 
            {
                
                LogHandler::verbose(_TAG, "Websocket tcode in: %s", msg);
                xQueueSend(m_TCodeQueue, msg, 0);
// Serial.print("Time between ws calls: ");
// Serial.println(millis() - lastCall);
// //Serial.println(msg);
// lastCall = millis();
                //executeTCode(msg);
            }
            // if (strcmp(msg, SettingsHandler::HandShakeChannel) == 0) 
            // {
            //     sendCommand(SettingsHandler::TCodeVersionName);
            // }
        }
        else
        {
            LogHandler::debug(_TAG, "Websocket command in: %s", msg);
            JsonDocument doc; //255
            DeserializationError::Code code;
            if (LogHandler::logDeserializationError(_TAG, deserializeJson(doc, msg), "websocket json", code)) 
            {
                return;
            }
            JsonObject jsonObj = doc.as<JsonObject>();

            if(!jsonObj["command"].isNull()) 
            {
                String command = jsonObj["command"].as<String>();
                if(command == "setBatteryFull") {
                    BatteryHandler::setBatteryToFull();
                } else if(command == "setting") {
                    SettingFile file = SettingFile::NONE;
                    JsonObject messageObj = jsonObj["message"].as<JsonObject>();
                    SettingType type = messageObj["type"].as<SettingType>();
                    const char* name = messageObj["name"].as<const char*>();
                    switch(type) {
                        case SettingType::String: {
                            const char* value = messageObj["value"].as<const char*>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::Number: {
                            int value = messageObj["value"].as<int>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::Boolean: {
                            bool value = messageObj["value"].as<bool>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::Float: {
                            float value = messageObj["value"].as<float>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::Double: {
                            double value = messageObj["value"].as<double>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::ArrayInt: {
                            std::vector<int> value = messageObj["value"].as<std::vector<int>>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        case SettingType::ArrayString: {
                            std::vector<const char*> value = messageObj["value"].as<std::vector<const char*>>();
                            file = SettingsFactory::getInstance()->setValue(name, value, true);
                            break;
                        }
                        default: {
                            LogHandler::error(_TAG, "[WebSocketBase] processWebSocketTextMessage: invalid setting type: %i for %s.", type, name);
                            // sendError("Error saving setting!");
                            char returnBuffer[MAX_WS_MESSAGE] = {0};
                            messageObj["status"] = "Invalid setting type";
                            size_t returnlen = serializeJson(messageObj, returnBuffer);
                            sendCommand("saveFail", 9, returnBuffer, returnlen);
                            // TODO figure out how to callback in front end to revert UI
                            // sendCommand("saveFail", returnBuffer, MAX_COMMAND_LENGTH, returnlen);
                            return;
                        }
                        
                    }
                    if(file == SettingFile::NONE) {
                        LogHandler::error(_TAG, "[WebSocketBase] processWebSocketTextMessage: Setting not found: %s.", name);
                        // sendError("Error saving setting!");
                        char returnBuffer[MAX_WS_MESSAGE] = {0};
                        messageObj["status"] = "Setting not found";
                        size_t returnlen = serializeJson(messageObj, returnBuffer);
                        sendCommand("saveFail", 9, returnBuffer, returnlen);
                        // TODO figure out how to callback in front end to revert UI
                        // sendCommand("saveFail", returnBuffer, MAX_COMMAND_LENGTH, returnlen);
                        return;
                    }
                    char returnBuffer[MAX_WS_MESSAGE] = {0};
                    messageObj["status"] = "Success";
                    size_t returnlen = serializeJson(messageObj, returnBuffer);
                    sendCommand("saveSuccess", 12, returnBuffer, returnlen);
                }
                // String* message = jsonObj["message"];
                // Serial.print("Recieved websocket tcode message: ");
                // Serial.println(message->c_str());
                // if(m_TCodeQueue == NULL)return;
                // xQueueSend(m_TCodeQueue, &message, 0);
            } 
            // else 
            // {
            //     LogHandler::verbose(_TAG, "Websocket tcode in JSON: %s", msg);
            //     char tcode[MAX_COMMAND];
            //     SettingsHandler::processTCodeJson(tcode, msg);
            //     // Serial.print("tcode JSON converted:");
            //     // Serial.println(tcode);
            //     xQueueSend(m_TCodeQueue, tcode, 0);
            // }
        }
    }


private:
    const char* _TAG = "webSocket-base";
    bool isBaseInitialized = false;
    int messageLimit = 5000;
    unsigned long lastMessage = millis();

    bool isLogCommand(const char* command, const size_t& len) 
    {
        return strncmp(command, "log", len) == 0 ||
        strncmp(command, "verbose", len) == 0 ||
        strncmp(command, "debug", len) == 0 ||
        strncmp(command, "error", len) == 0 ||
        strncmp(command, "warn", len) == 0 ||
        strncmp(command, "info", len) == 0;
    }

};